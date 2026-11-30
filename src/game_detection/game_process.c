#include "game_detection/game_process.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>

#define GAME_EXECUTABLE "eboot.bin"

typedef struct {
  uint32_t app_id;
  uint64_t unknown1;
  uint32_t app_type;
  char title_id[10];
  char unknown2[0x3c];
} app_info;

int sceKernelGetAppInfo(pid_t pid, app_info *info);

static void *read_process_table(size_t *size) {
  int query[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};

  if (sysctl(query, 4, NULL, size, NULL, 0) != 0 || *size == 0) {
    return NULL;
  }

  void *table = malloc(*size);
  if (table && sysctl(query, 4, table, size, NULL, 0) != 0) {
    free(table);
    return NULL;
  }
  return table;
}

static bool process_title_id(pid_t pid, char title_id[TITLE_ID_SIZE]) {
  app_info info;
  memset(&info, 0, sizeof(info));

  if (sceKernelGetAppInfo(pid, &info) != 0) {
    return false;
  }
  info.title_id[sizeof(info.title_id) - 1] = '\0';
  return title_id_copy_game(info.title_id, title_id);
}

bool game_process_title_id(char title_id[TITLE_ID_SIZE]) {
  size_t size = 0;
  char *table = read_process_table(&size);
  if (!table) {
    return false;
  }

  pid_t newest_pid = -1;
  for (char *entry = table; entry < table + size;) {
    struct kinfo_proc *process = (struct kinfo_proc *)entry;
    if (process->ki_structsize <= 0) {
      break;
    }
    entry += process->ki_structsize;

    char candidate[TITLE_ID_SIZE];
    if (strcmp(process->ki_comm, GAME_EXECUTABLE) == 0 &&
        process->ki_pid > newest_pid &&
        process_title_id(process->ki_pid, candidate)) {
      newest_pid = process->ki_pid;
      memcpy(title_id, candidate, TITLE_ID_SIZE);
    }
  }

  free(table);
  return newest_pid >= 0;
}
