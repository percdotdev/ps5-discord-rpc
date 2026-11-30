#include "storage/data_directory.h"

#include <errno.h>
#include <sys/stat.h>

int data_directory_ensure(void) {
  if (mkdir(DATA_DIRECTORY, 0777) == 0 || errno == EEXIST) {
    return 0;
  }
  return -1;
}
