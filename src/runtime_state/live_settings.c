#include "runtime_state/live_settings.h"

#include <pthread.h>

static pthread_mutex_t settings_lock = PTHREAD_MUTEX_INITIALIZER;
static config current_settings;
static unsigned generation;

void live_settings_init(const config *settings) {
  pthread_mutex_lock(&settings_lock);
  current_settings = *settings;
  pthread_mutex_unlock(&settings_lock);
}

void live_settings_read(config *settings) {
  pthread_mutex_lock(&settings_lock);
  *settings = current_settings;
  pthread_mutex_unlock(&settings_lock);
}

unsigned live_settings_generation(void) {
  pthread_mutex_lock(&settings_lock);
  unsigned value = generation;
  pthread_mutex_unlock(&settings_lock);
  return value;
}

int live_settings_replace(const config *settings) {
  if (config_save(settings) != 0) {
    return -1;
  }

  pthread_mutex_lock(&settings_lock);
  current_settings = *settings;
  generation++;
  pthread_mutex_unlock(&settings_lock);
  return 0;
}
