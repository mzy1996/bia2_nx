/* check.c -- what the launcher screen says about the game data.
 *
 * The game program checks the cache again at start-up; this is the same
 * check early enough that a player sees it on the launcher's screen, before
 * anything is written. MIT.
 */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "launcher.h"
#include "port_config.h"

static int exists(const char *rel) {
  char path[512];
  snprintf(path, sizeof path, "/switch/" PORT_NAME "/%s", rel);
  struct stat st;
  return stat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0;
}

int port_launcher_check(char *status, size_t scap, char *help, size_t hcap) {
  const int obj = exists("gameloft/games/bia2/obj");
  const int snd = exists("gameloft/games/bia2/sounds/sound_0000.ogg");
  if (obj && snd) {
    snprintf(status, scap, "game data: found (gameloft/games/bia2)");
    return 0;
  }
  snprintf(status, scap, "game data: %s", obj ? "sounds missing" : "missing");
  snprintf(help, hcap,
           "Copy the game's cache folder to:\n"
           "  /switch/" PORT_NAME "/gameloft/games/bia2/\n"
           "so that gameloft/games/bia2/obj and sounds/sound_0000.ogg exist.\n"
           "The 1.0.4 APK goes in /switch/" PORT_NAME "/ too.");
  return 1;
}

void port_launcher_apk_help(void) {
  printf("\n  Copy the 1.0.4 APK of Brothers in Arms 2 (any file name) to:\n"
         "    /switch/" PORT_NAME "/\n"
         "  It must contain lib/armeabi-v7a/libbia2.so (6999263 bytes).\n"
         "  Also copy the cache to /switch/" PORT_NAME "/gameloft/games/bia2/.\n");
}
