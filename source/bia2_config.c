/* bia2_config.c -- config.ini for the BIA2 port. MIT. */
#include <stdio.h>
#include <string.h>

#include <switch.h>

#include "rt_cfg.h"
#include "rt_settings.h"
#include "util.h"

#include "bia2.h"

Bia2Config g_bia2_cfg = {
    .fps60 = 1,
    .engine_w = 800,
    .engine_h = 480,
    .language = 0,
    .scale_mode = 0,
    .log_jni = 0,
};

static int s_fps = 60;
static int s_language = 0; /* 0 auto, 1 en, 2 de, ... 7 zh */

static const CfgOpt k_opts[] = {
    CFG_ROW_RESOLUTION("auto", CFG_HELP_RESOLUTION),
    {"display", "fps", "60", "Frame rate: 60 or 30.", CFG_INT, "60,30", &s_fps, 0, 0, 0, 0},
    {"display", "engine_width", "800",
     "Width the engine believes it renders at. Leave at 800; the port scales\n"
     "# the picture to the window.",
     CFG_INT, "800,960,1280", &g_bia2_cfg.engine_w, 0, 0, 0, 0},
    {"display", "engine_height", "480",
     "Height the engine believes it renders at. 800x480 is the game's design\n"
     "# surface; taller values clip its 1024x512 effect target.",
     CFG_INT, "480,540,600,720", &g_bia2_cfg.engine_h, 0, 0, 0, 0},
    {"display", "scale_mode", "stretch",
     "stretch fills the whole window (5:3 -> 16:9); aspect keeps the shape\n"
     "# with black bars at the sides.",
     CFG_CHOICE, "stretch,aspect", &g_bia2_cfg.scale_mode, 0, 0, 0, 0},
    {"game", "language", "auto",
     "auto follows the console; otherwise en, de, fr, it, es, jp or zh.",
     CFG_CHOICE, "auto,en,de,fr,it,es,jp,zh", &s_language, 0, 0, 0, 0},
    CFG_ROW_BOOST(CFG_HELP_BOOST, NULL),
    CFG_ROW_GL_SELFTEST(NULL),
    CFG_ROW_BOOT_LOG(CFG_HELP_BOOT_LOG, NULL),
    CFG_ROW_LOG_JNI(CFG_HELP_LOG_JNI, &g_bia2_cfg.log_jni),
};

static const CfgTable k_table = {
    .opts = k_opts,
    .nopts = CFG_COUNT(k_opts),
    .version = 1,
};

/* The engine's language index: 0 en, 1 de, 2 fr, 3 it, 4 es, 5 jp, 6 zh. The
 * 1.0.4 cache ships TEXT_EN/DE/FR/IT/SP/JP/CH; Russian and anything else get
 * English. */
static int console_language(void) {
  u64 code = 0;
  if (R_FAILED(appletGetDesiredLanguage(&code)))
    return 0;
  switch ((SetLanguage)code) {
  case SetLanguage_JA: return 5;
  case SetLanguage_DE: return 1;
  case SetLanguage_FR:
  case SetLanguage_FRCA: return 2;
  case SetLanguage_IT: return 3;
  case SetLanguage_ES:
  case SetLanguage_ES419: return 4;
  case SetLanguage_ZHCN:
  case SetLanguage_ZHTW:
  case SetLanguage_ZHHANS:
  case SetLanguage_ZHHANT: return 6;
  default: return 0;
  }
}

static void apply(void) {
  g_bia2_cfg.fps60 = s_fps >= 60;
  g_bia2_cfg.language = s_language > 0 ? s_language - 1 : console_language();
  g_bia2_cfg.log_jni = rt_config()->log_jni;
  debugPrintf("[cfg] engine %dx%d, %d fps, language %d, scale %s, log_jni %d\n",
              g_bia2_cfg.engine_w, g_bia2_cfg.engine_h, g_bia2_cfg.fps60,
              g_bia2_cfg.language, g_bia2_cfg.scale_mode ? "aspect" : "stretch",
              g_bia2_cfg.log_jni);
}

/* main.c calls this before anything else. */
void dcr_config_load(void) {
  rt_config_load(&k_table);
  apply();
}

