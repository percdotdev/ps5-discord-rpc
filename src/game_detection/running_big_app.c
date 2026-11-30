#include "game_detection/running_big_app.h"

int sceSystemServiceGetAppIdOfRunningBigApp(void);
int sceSystemServiceGetAppTitleId(int app_id, char *title_id);

bool running_big_app_title_id(char title_id[TITLE_ID_SIZE]) {
  int app_id = sceSystemServiceGetAppIdOfRunningBigApp();
  if (app_id <= 0) {
    return false;
  }

  char reported[64] = {0};
  if (sceSystemServiceGetAppTitleId(app_id, reported) != 0) {
    return false;
  }
  return title_id_copy_game(reported, title_id);
}
