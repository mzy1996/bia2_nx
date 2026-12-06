/* bia2_main.c -- Brothers in Arms 2: Global Front HD on android32.
 *
 * The order is GameRenderer.onSurfaceCreated() from the 1.0.4 classes.dex,
 * the same sequence the PS Vita port established:
 *
 *   GameRenderer.nativeGetJNIEnv(env, thiz)   -> the engine caches mEnv
 *   GLResLoader.nativeInit(env, clazz)
 *   GLMediaPlayer.nativeInit(env, clazz)
 *   BIA2.nativeInit(env, clazz)
 *   GameRenderer.nativeInit(0, 1, w, h, lang) -> appInit(), ApplicationImpl::Init()
 *   GameRenderer.nativeRender()               one per frame
 *
 * libbia2.so exports no JNI_OnLoad and no android_main; the six entry points
 * are plain Java_* symbols and are called directly with the runtime's JNIEnv.
 * MIT.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>

#include "dcr_boost.h"
#include "dcr_path.h"
#include "dcr_setup.h"
#include "error.h"
#include "jni.h"
#include "port_config.h"
#include "rt_applet.h"
#include "rt_apkfind.h"
#include "rt_audout.h"
#include "rt_boot.h"
#include "rt_cfg.h"
#include "rt_pad.h"
#include "rt_window.h"
#include "so_util.h"
#include "util.h"

#include "bia2.h"

so_module g_bia2_mod;
const char *g_bia2_data_dir;
int g_bia2_frame_no;
int g_bia2_engine_ready;

JObj *g_bia2_cls_bia2;
JObj *g_bia2_cls_renderer;
JObj *g_bia2_cls_view;
JObj *g_bia2_cls_media;
JObj *g_bia2_cls_res;

static const char *const k_libs[] = {BIA2_LIB};

/* res/raw out of the APK: GLResLoader.getSoundRaw(i) opens
 * <root>/res/raw/raw_%03d.ogg. Only a handful of files. */
static void setup_res_raw(RtSetupCtx *ctx) {
  if (!ctx->apk)
    return;
  const int n = mz_zip_reader_get_num_files(ctx->apk);
  char name[512], dst[DCR_PATH_MAX];
  for (int i = 0; i < n; i++) {
    if (mz_zip_reader_is_file_a_directory(ctx->apk, i))
      continue;
    if (!mz_zip_reader_get_filename(ctx->apk, i, name, sizeof name))
      continue;
    if (strncmp(name, "res/raw/", 8))
      continue;
    snprintf(dst, sizeof dst, "%s/res/raw/%s", dcr_game_root(), name + 8);
    rt_mkdirs_for(dst);
    if (rt_setup_extract_entry(ctx->apk, i, dst, "res/raw", 0, 0) != 0)
      debugPrintf("[setup] res/raw/%s: extraction failed\n", name + 8);
  }
  debugPrintf("[setup] res/raw extracted\n");
}

static const RtSetupStep k_steps[] = {
    {"res/raw", RT_STEP_WITH_ZIP, 150, 165, setup_res_raw},
};

const RtSetupPlan port_setup_plan = {
    .libs = k_libs,
    .nlibs = 1,
    .apk_requirement = "Brothers in Arms 2: Global Front HD 1.0.4 for armeabi-v7a",
    .libs_p0 = 0,
    .libs_p1 = 150,
    .steps = k_steps,
    .nsteps = 1,
};

const char *port_apk_help(void) {
  return "Copy the 1.0.4 APK of your own Brothers in Arms 2: Global Front HD to\n"
         "/switch/" PORT_NAME "/ (any name; it must contain\n"
         "lib/armeabi-v7a/" BIA2_LIB ", 6999263 bytes), and the game cache to\n"
         "/switch/" PORT_NAME "/gameloft/games/bia2/\n"
         "(obj, sprites, sounds/, TEXT_*, ...).";
}

int port_after_apk_find(void) { return 0; }

void port_audio_selftest(void) {
  /* bia2_audio.c starts audout in port_run, after the engine's classes are
   * made; the runtime's own selftest runs there. */
}

static int has_file(const char *dir, const char *name) {
  char path[DCR_PATH_MAX];
  snprintf(path, sizeof path, "%s/%s/%s", dcr_game_root(), dir, name);
  return rt_file_size(path) > 0;
}

static void pick_data_dir(void) {
  static const char *const dirs[] = {
      "gameloft/games/bia2",
      "gameloft/games/BIA2",
      "bia2",
      "BIA2",
  };
  for (unsigned i = 0; i < sizeof dirs / sizeof dirs[0]; i++) {
    if (has_file(dirs[i], "obj") && has_file(dirs[i], "sounds/sound_0000.ogg")) {
      g_bia2_data_dir = dirs[i];
      debugPrintf("[bia2] data: %s\n", g_bia2_data_dir);
      return;
    }
  }
  fatal_error("The game's cache is missing or incomplete. It needs at least\n"
              "obj and sounds/sound_0000.ogg under\n"
              "  %s/gameloft/games/bia2/\n\n%s",
              dcr_game_root(), port_apk_help());
}

/* SCREEN_WIDTH/SCREEN_HEIGHT live in .rodata; they are writable only between
 * so_map_writable() and so_finalize(). The engine's static initializers read
 * them, so the write must happen before its constructors run. */
static void patch_screen_size(void) {
  uintptr_t w = so_try_find_addr_rx(&g_bia2_mod, "SCREEN_WIDTH");
  uintptr_t h = so_try_find_addr_rx(&g_bia2_mod, "SCREEN_HEIGHT");
  if (w)
    *(int *)w = g_bia2_cfg.engine_w;
  if (h)
    *(int *)h = g_bia2_cfg.engine_h;
  debugPrintf("[bia2] SCREEN_WIDTH %s, SCREEN_HEIGHT %s -> %dx%d\n", w ? "patched" : "MISSING",
              h ? "patched" : "MISSING", g_bia2_cfg.engine_w, g_bia2_cfg.engine_h);
}

int port_load(const char *apk) {
  dcr_setup_from_apk(apk);

  char path[DCR_PATH_MAX];
  rt_root_path(path, sizeof path, BIA2_LIB);
  if (so_load(&g_bia2_mod, path, NULL, PORT_SO_REGION_BYTES) != 0)
    fatal_error("Could not load %s.", path);
  so_relocate(&g_bia2_mod);
  int missing = so_resolve(&g_bia2_mod, NULL, 0, 1);
  if (missing > 0)
    debugPrintf("[bia2] WARNING: %d unresolved imports (see the lines above)\n", missing);
  so_fix_kuser_helpers(&g_bia2_mod);
  so_map_writable(&g_bia2_mod);
  patch_screen_size();
  so_finalize(&g_bia2_mod);

  unsigned long size = (unsigned long)rt_file_size(path);
  debugPrintf("[bia2] %s (%lu bytes) mapped at %p\n", BIA2_LIB, size,
              g_bia2_mod.load_virtbase);
  if (size != BIA2_LIB_SIZE)
    debugPrintf("[bia2] WARNING: expected %lu bytes (1.0.4); this may be another build\n",
                (unsigned long)BIA2_LIB_SIZE);

  pick_data_dir();
  return 0;
}

typedef void (*fn_void)(void *, void *);
typedef void (*fn_class_init)(void *, void *);
typedef void (*fn_renderer_init)(void *, void *, int, int, int, int, int);
typedef void (*fn_resize)(void *, void *, int, int);
typedef void (*fn_key)(void *, int);

static fn_void f_render, f_pause, f_resume;
static fn_resize f_resize;

static void *need(const char *name) {
  char sym[192];
  snprintf(sym, sizeof sym, "%s%s", BIA2_PFX, name);
  void *p = (void *)so_try_find_addr_rx(&g_bia2_mod, sym);
  if (!p)
    fatal_error("%s has no %s. This is not a Brothers in Arms 2 1.0.4 engine "
                "library this port can run.",
                BIA2_LIB, sym);
  return p;
}

static JObj *class_obj(const char *name) {
  JClass *c = jni_class(name);
  return c ? c->obj : NULL;
}

void port_run(void) {
  jni_init();
  g_jni_log = g_bia2_cfg.log_jni;

  const char *pkg = "com/gameloft/android/GAND/GloftBia2/bia2/";
  char cls[192];
  snprintf(cls, sizeof cls, "%sBIA2", pkg);
  g_bia2_cls_bia2 = class_obj(cls);
  snprintf(cls, sizeof cls, "%sGameRenderer", pkg);
  g_bia2_cls_renderer = class_obj(cls);
  snprintf(cls, sizeof cls, "%sGameGLSurfaceView", pkg);
  g_bia2_cls_view = class_obj(cls);
  snprintf(cls, sizeof cls, "%sGLMediaPlayer", pkg);
  g_bia2_cls_media = class_obj(cls);
  snprintf(cls, sizeof cls, "%sGLResLoader", pkg);
  g_bia2_cls_res = class_obj(cls);
  if (!g_bia2_cls_bia2 || !g_bia2_cls_renderer || !g_bia2_cls_view || !g_bia2_cls_media ||
      !g_bia2_cls_res)
    fatal_error("The game's JNI classes could not be created.");
  debugPrintf("[bia2] JNI classes ready\n");

  /* System.loadLibrary happens long before the GLSurfaceView exists: nothing
   * in the engine's constructors may need a context. */
  debugPrintf("[bia2] running the engine's constructors\n");
  so_execute_init_array(&g_bia2_mod);
  debugPrintf("[bia2] constructors done\n");

  /* GameRenderer.nativeInit() runs appInit() and starts issuing GL calls, so
   * the context has to exist first. */
  if (bia2_gl_init() != 0)
    fatal_error("The graphics could not start:\n%s\n\n(debug.log has the EGL details.)",
                bia2_gl_error());
  bia2_gl_set_interval(g_bia2_cfg.fps60 ? 1 : 2);

  /* The engine has no video decoder; the port plays intro.mjpeg (built from
   * the game intro.mp4 by tools/make_intro.py) before the engine starts. */
  bia2_intro_play();

  bia2_audio_init();

  fn_class_init get_env = (fn_class_init)need("GameRenderer_nativeGetJNIEnv");
  fn_class_init res_init = (fn_class_init)need("GLResLoader_nativeInit");
  fn_class_init media_init = (fn_class_init)need("GLMediaPlayer_nativeInit");
  fn_class_init bia2_init = (fn_class_init)need("BIA2_nativeInit");
  fn_renderer_init renderer_init = (fn_renderer_init)need("GameRenderer_nativeInit");
  f_render = (fn_void)need("GameRenderer_nativeRender");
  f_resize = (fn_resize)so_try_find_addr_rx(&g_bia2_mod, BIA2_PFX "GameRenderer_nativeResize");
  f_resume = (fn_void)so_try_find_addr_rx(&g_bia2_mod, BIA2_PFX "GameGLSurfaceView_nativeResume");
  f_pause = (fn_void)so_try_find_addr_rx(&g_bia2_mod, BIA2_PFX "GameGLSurfaceView_nativePause");

  bia2_input_init();

  /* nativeGetJNIEnv must be first: every other native reads the engine's
   * cached mEnv, not the env it is handed. */
  get_env(g_jni_env, g_bia2_cls_renderer);
  debugPrintf("[bia2] mEnv primed\n");
  res_init(g_jni_env, g_bia2_cls_res);
  debugPrintf("[bia2] GLResLoader.nativeInit done\n");
  media_init(g_jni_env, g_bia2_cls_media);
  debugPrintf("[bia2] GLMediaPlayer.nativeInit done\n");
  bia2_init(g_jni_env, g_bia2_cls_bia2);
  debugPrintf("[bia2] BIA2.nativeInit done\n");

  renderer_init(g_jni_env, g_bia2_cls_renderer, 0, 1, g_bia2_cfg.engine_w,
                g_bia2_cfg.engine_h, g_bia2_cfg.language);
  debugPrintf("[bia2] GameRenderer.nativeInit done (%dx%d, lang %d)\n",
              g_bia2_cfg.engine_w, g_bia2_cfg.engine_h, g_bia2_cfg.language);

  const char *app_path = (const char *)so_try_find_addr_rx(&g_bia2_mod, "g_appPath");
  int *request_exit = (int *)so_try_find_addr_rx(&g_bia2_mod, "mbAppRequestExit");
  debugPrintf("[bia2] engine data path: %s\n", app_path ? app_path : "?");
  if (request_exit && *request_exit)
    fatal_error("ApplicationImpl::Init() failed. Are the game files in\n"
                "%s/%s/ ? (obj, sprites, sounds/, TEXT_*, ...)",
                dcr_game_root(), g_bia2_data_dir ? g_bia2_data_dir : "gameloft/games/bia2");

  debugPrintf("[bia2] entering the render loop\n");
  uint64_t frame = 0;
  while (!rt_exit_requested() && appletMainLoop()) {
    rt_applet_poll();
    if (!rt_focused()) {
      svcSleepThread(50000000LL);
      continue;
    }
    dcr_boost_frame_begin();
    bia2_input_poll();
    f_render(g_jni_env, g_bia2_cls_renderer);
    bia2_gl_swap();
    bia2_audio_frame();
    g_bia2_frame_no = (int)++frame;
    dcr_boost_frame_end(frame);
    if (frame <= 3)
      debugPrintf("[bia2] frame %llu presented\n", (unsigned long long)frame);
  }
  debugPrintf("[bia2] exit after %llu frames\n", (unsigned long long)frame);
  bia2_audio_shutdown();
  rt_applet_stop();
  log_flush_ring();
}

void port_focus_lost(void) {
  if (f_pause && g_bia2_cls_view)
    f_pause(g_jni_env, g_bia2_cls_view);
}

void port_focus_gained(void) {
  if (f_resume && g_bia2_cls_view)
    f_resume(g_jni_env, g_bia2_cls_view);
}

void bia2_request_exit(void) { rt_request_exit(); }




