#include "tls/tls_stream.h"

#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>

#include "journal/journal.h"
#include "tls/tcp_socket.h"
#include "tls/trust_anchors.h"

#define MAX_STALLED_ATTEMPTS 4

struct tls_stream {
  int socket_fd;
  pthread_mutex_t lock;
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config ssl_config;
  mbedtls_x509_crt trusted_roots;
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context random;
};

static int is_retryable(int result) {
  return result == MBEDTLS_ERR_SSL_WANT_READ ||
         result == MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int socket_send(void *context, const unsigned char *bytes,
                       size_t length) {
  ssize_t sent = send(*(int *)context, bytes, length, 0);
  if (sent >= 0) {
    return (int)sent;
  }
  return errno == EAGAIN || errno == EINTR ? MBEDTLS_ERR_SSL_WANT_WRITE
                                           : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}

static int socket_receive(void *context, unsigned char *bytes, size_t length) {
  ssize_t received = recv(*(int *)context, bytes, length, 0);
  if (received >= 0) {
    return (int)received;
  }
  return errno == EAGAIN || errno == EINTR ? MBEDTLS_ERR_SSL_WANT_READ
                                           : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}

static void log_tls_error(const char *step, int result) {
  char reason[128];
  mbedtls_strerror(result, reason, sizeof(reason));
  journal_error("tls: %s failed: %s (-0x%04x)", step, reason,
                (unsigned)-result);
}

static int configure(tls_stream *stream, const char *host) {
  int result = mbedtls_ctr_drbg_seed(&stream->random, mbedtls_entropy_func,
                                     &stream->entropy, NULL, 0);
  if (result == 0) {
    result = mbedtls_x509_crt_parse(&stream->trusted_roots,
                                    (const unsigned char *)trust_anchors_pem,
                                    trust_anchors_pem_size);
  }
  if (result == 0) {
    result = mbedtls_ssl_config_defaults(
        &stream->ssl_config, MBEDTLS_SSL_IS_CLIENT,
        MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
  }
  if (result != 0) {
    return result;
  }

  mbedtls_ssl_conf_authmode(&stream->ssl_config, MBEDTLS_SSL_VERIFY_REQUIRED);
  mbedtls_ssl_conf_ca_chain(&stream->ssl_config, &stream->trusted_roots, NULL);
  mbedtls_ssl_conf_rng(&stream->ssl_config, mbedtls_ctr_drbg_random,
                       &stream->random);
  mbedtls_ssl_conf_max_tls_version(&stream->ssl_config,
                                   MBEDTLS_SSL_VERSION_TLS1_2);

  result = mbedtls_ssl_setup(&stream->ssl, &stream->ssl_config);
  if (result == 0) {
    result = mbedtls_ssl_set_hostname(&stream->ssl, host);
  }
  return result;
}

static int handshake(tls_stream *stream) {
  int result;
  int stalled = 0;

  mbedtls_ssl_set_bio(&stream->ssl, &stream->socket_fd, socket_send,
                      socket_receive, NULL);
  do {
    result = mbedtls_ssl_handshake(&stream->ssl);
  } while (is_retryable(result) && ++stalled < MAX_STALLED_ATTEMPTS);

  return result;
}

tls_stream *tls_stream_connect(const char *host, const char *port,
                               dns_policy dns) {
  tls_stream *stream = calloc(1, sizeof(*stream));
  if (!stream) {
    return NULL;
  }

  stream->socket_fd = -1;
  pthread_mutex_init(&stream->lock, NULL);
  mbedtls_ssl_init(&stream->ssl);
  mbedtls_ssl_config_init(&stream->ssl_config);
  mbedtls_x509_crt_init(&stream->trusted_roots);
  mbedtls_entropy_init(&stream->entropy);
  mbedtls_ctr_drbg_init(&stream->random);
  psa_crypto_init();

  int result = configure(stream, host);
  if (result != 0) {
    log_tls_error("setup", result);
    tls_stream_close(stream);
    return NULL;
  }

  stream->socket_fd = tcp_socket_connect(host, port, dns);
  if (stream->socket_fd < 0) {
    journal_error("tls: cannot reach %s:%s", host, port);
    tls_stream_close(stream);
    return NULL;
  }

  result = handshake(stream);
  if (result != 0) {
    log_tls_error("handshake", result);
    tls_stream_close(stream);
    return NULL;
  }
  return stream;
}

int tls_stream_write(tls_stream *stream, const uint8_t *bytes, size_t length) {
  size_t written = 0;
  int stalled = 0;

  pthread_mutex_lock(&stream->lock);
  while (written < length && stalled < MAX_STALLED_ATTEMPTS) {
    int result =
        mbedtls_ssl_write(&stream->ssl, bytes + written, length - written);
    if (result > 0) {
      written += (size_t)result;
      stalled = 0;
    } else if (is_retryable(result)) {
      stalled++;
    } else {
      break;
    }
  }
  pthread_mutex_unlock(&stream->lock);

  return written == length ? 0 : -1;
}

static size_t buffered_bytes(tls_stream *stream) {
  pthread_mutex_lock(&stream->lock);
  size_t available = mbedtls_ssl_get_bytes_avail(&stream->ssl);
  if (available == 0 && mbedtls_ssl_check_pending(&stream->ssl)) {
    available = 1;
  }
  pthread_mutex_unlock(&stream->lock);
  return available;
}

int tls_stream_read(tls_stream *stream, uint8_t *bytes, size_t capacity,
                    int timeout_ms) {
  if (buffered_bytes(stream) == 0) {
    int readable = tcp_socket_wait_readable(stream->socket_fd, timeout_ms);
    if (readable <= 0) {
      return readable == 0 ? TLS_STREAM_TIMEOUT : TLS_STREAM_CLOSED;
    }
  }

  pthread_mutex_lock(&stream->lock);
  int result = mbedtls_ssl_read(&stream->ssl, bytes, capacity);
  pthread_mutex_unlock(&stream->lock);

  if (result > 0) {
    return result;
  }
  return is_retryable(result) ? TLS_STREAM_TIMEOUT : TLS_STREAM_CLOSED;
}

void tls_stream_interrupt(tls_stream *stream) {
  shutdown(stream->socket_fd, SHUT_RDWR);
}

void tls_stream_close(tls_stream *stream) {
  if (!stream) {
    return;
  }
  if (stream->socket_fd >= 0) {
    close(stream->socket_fd);
  }

  mbedtls_ssl_free(&stream->ssl);
  mbedtls_ssl_config_free(&stream->ssl_config);
  mbedtls_x509_crt_free(&stream->trusted_roots);
  mbedtls_ctr_drbg_free(&stream->random);
  mbedtls_entropy_free(&stream->entropy);
  pthread_mutex_destroy(&stream->lock);
  free(stream);
}
