#include "game_detection/foreground_title.h"

#include "game_detection/game_process.h"
#include "game_detection/running_big_app.h"
#include "game_detection/sandbox_mount.h"

bool foreground_title_detect(char title_id[TITLE_ID_SIZE]) {
  return running_big_app_title_id(title_id) ||
         game_process_title_id(title_id) || sandbox_mount_title_id(title_id);
}
