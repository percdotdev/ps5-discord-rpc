#include "toast/toast.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  char reserved[45];
  char message[3075];
} notification_request;

int sceKernelSendNotificationRequest(int device, notification_request *request,
                                     size_t size, int blocking);

void toast_show(const char *format, ...) {
  notification_request request;
  va_list arguments;

  memset(&request, 0, sizeof(request));
  va_start(arguments, format);
  vsnprintf(request.message, sizeof(request.message), format, arguments);
  va_end(arguments);

  sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
}
