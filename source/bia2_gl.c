/* bia2_gl.c -- the GL context the game's Java side would have made.
 *
 * libbia2.so is OpenGL ES 1.1 fixed function only (glMatrixMode, glLight*,
 * glTexEnv*, glVertexPointer, the OES framebuffer extension). An ES 2 context
 * has no fixed-function pipeline, so the port makes an ES 1.1 context once,
 * before GameRenderer.nativeInit(), on the thread that then runs the engine.
 *
 * Same shape as nova_nx's nova_gl.c (the other GLES 1.1 Gameloft port); the
 * context and probe are shared. MIT.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <switch.h>

#include "dcr_boost.h"
#include "dcr_path.h"
#include "gl_layer.h"
#include "rt_window.h"
#include "util.h"

#include "bia2.h"

typedef int32_t EGLint;
typedef uint32_t EGLBoolean;
#define EGL_SUCCESS                0x3000
#define EGL_ALPHA_SIZE             0x3021
#define EGL_BLUE_SIZE              0x3022
#define EGL_GREEN_SIZE             0x3023
#define EGL_RED_SIZE               0x3024
#define EGL_DEPTH_SIZE             0x3025
#define EGL_STENCIL_SIZE           0x3026
#define EGL_SURFACE_TYPE           0x3033
#define EGL_NONE                   0x3038
#define EGL_RENDERABLE_TYPE        0x3040
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_WINDOW_BIT             0x0004
#define EGL_OPENGL_ES_BIT          0x0001
#define EGL_OPENGL_ES2_BIT         0x0004

void *b_eglGetDisplay(void *native);
EGLBoolean b_eglInitialize(void *dpy, EGLint *major, EGLint *minor);
EGLint b_eglGetError(void);
EGLBoolean b_eglChooseConfig(void *dpy, const EGLint *attrs, void **configs, EGLint cap,
                             EGLint *num);
void *b_eglCreateWindowSurface(void *dpy, void *cfg, void *win, const EGLint *attrs);
void *b_eglCreateContext(void *dpy, void *cfg, void *share, const EGLint *attrs);
EGLBoolean b_eglMakeCurrent(void *dpy, void *draw, void *read, void *ctx);
EGLBoolean b_eglSwapInterval(void *dpy, EGLint interval);
EGLBoolean b_eglSwapBuffers(void *dpy, void *surface);

static void *s_dpy, *s_surf, *s_ctx;
static int s_w, s_h;
static int s_es1;
static char s_err[96];

const char *bia2_gl_error(void) { return s_err[0] ? s_err : "unknown"; }

void bia2_gl_size(int *w, int *h) {
  if (w)
    *w = s_w;
  if (h)
    *h = s_h;
}

static void set_shader_cache_dir(void) {
  static char dir[192];
  snprintf(dir, sizeof dir, "%s/mesa_cache", dcr_game_root());
  mkdir(dir, 0777);
  setenv("MESA_GLSL_CACHE_DISABLE", "0", 1);
  setenv("MESA_GLSL_CACHE_DIR", dir, 1);
}

/* glMatrixMode is the ES 1 fixed pipeline's marker (NULL from an ES 2-only
 * driver); the OES framebuffer pair is the engine's render target. */
static void probe(const char *when) {
  typedef const unsigned char *(*get_str_fn)(unsigned);
  get_str_fn get_str = (get_str_fn)dcr_gl_lookup("glGetString");
  if (get_str) {
    const char *vendor = (const char *)get_str(0x1F00);
    const char *renderer = (const char *)get_str(0x1F01);
    const char *version = (const char *)get_str(0x1F02);
    debugPrintf("[egl] %s: vendor %s | renderer %s | version %s\n", when, vendor ? vendor : "?",
                renderer ? renderer : "?", version ? version : "?");
  } else {
    debugPrintf("[egl] %s: no glGetString\n", when);
  }
  debugPrintf("[egl] %s: glMatrixMode %p, glGenFramebuffersOES %p, glOrthof %p\n", when,
              (void *)dcr_gl_lookup("glMatrixMode"), (void *)dcr_gl_lookup("glGenFramebuffersOES"),
              (void *)dcr_gl_lookup("glOrthof"));
}

/* bia2_gl_keep.c: the GLES 1 entry points the engine binds at run time. */
extern void *const bia2_gl_funcs[];
extern const int bia2_gl_keep_count;

int bia2_gl_init(void) {
  set_shader_cache_dir();
  debugPrintf("[egl] %d GLES 1 entry points linked (first %p)\n", bia2_gl_keep_count,
              bia2_gl_keep_count > 0 ? bia2_gl_funcs[0] : NULL);
  probe("before a context");

  s_dpy = b_eglGetDisplay(NULL);
  if (!s_dpy || !b_eglInitialize(s_dpy, NULL, NULL)) {
    snprintf(s_err, sizeof s_err, "no EGL display, error 0x%x", (unsigned)b_eglGetError());
    debugPrintf("[egl] %s\n", s_err);
    return -1;
  }

  /* The Adreno 220 the 1.0.4 data was built for: RGBA8888 + D24S8. */
  static const EGLint cfg_es1[] = {
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RED_SIZE,        8,                 EGL_GREEN_SIZE,    8,
      EGL_BLUE_SIZE,       8,                 EGL_ALPHA_SIZE,    8,
      EGL_DEPTH_SIZE,      24,                EGL_STENCIL_SIZE,  8,
      EGL_NONE};
  static const EGLint cfg_es1_d16[] = {
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RED_SIZE,        8,                 EGL_GREEN_SIZE,   8,
      EGL_BLUE_SIZE,       8,                 EGL_DEPTH_SIZE,   16,
      EGL_NONE};
  static const EGLint cfg_es2[] = {
      EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
      EGL_RED_SIZE,        8,                  EGL_GREEN_SIZE,   8,
      EGL_BLUE_SIZE,       8,                  EGL_ALPHA_SIZE,   8,
      EGL_DEPTH_SIZE,      24,                 EGL_STENCIL_SIZE, 8,
      EGL_NONE};

  void *cfg = NULL;
  EGLint n = 0;
  if (b_eglChooseConfig(s_dpy, cfg_es1, &cfg, 1, &n) && n >= 1) {
    s_es1 = 1;
    debugPrintf("[egl] config: ES1 RGBA8888 D24S8\n");
  } else if (b_eglChooseConfig(s_dpy, cfg_es1_d16, &cfg, 1, &n) && n >= 1) {
    s_es1 = 1;
    debugPrintf("[egl] config: ES1 RGB888 D16\n");
  } else if (b_eglChooseConfig(s_dpy, cfg_es2, &cfg, 1, &n) && n >= 1) {
    s_es1 = 0;
    debugPrintf("[egl] config: ES2 RGBA8888 D24S8 -- FALLBACK, the engine needs ES 1.1\n");
  }
  if (!cfg) {
    snprintf(s_err, sizeof s_err, "no usable window config (last error 0x%x)",
             (unsigned)b_eglGetError());
    debugPrintf("[egl] %s\n", s_err);
    return -1;
  }

  s_surf = b_eglCreateWindowSurface(s_dpy, cfg, nwindowGetDefault(), NULL);
  if (!s_surf) {
    snprintf(s_err, sizeof s_err, "no window surface, error 0x%x", (unsigned)b_eglGetError());
    debugPrintf("[egl] %s\n", s_err);
    return -1;
  }

  static const EGLint ctx1[] = {EGL_CONTEXT_CLIENT_VERSION, 1, EGL_NONE};
  static const EGLint ctx2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
  if (s_es1) {
    s_ctx = b_eglCreateContext(s_dpy, cfg, NULL, ctx1);
    if (!s_ctx || !b_eglMakeCurrent(s_dpy, s_surf, s_surf, s_ctx)) {
      debugPrintf("[egl] no GLES 1 context (error 0x%x): continuing for the log\n",
                  (unsigned)b_eglGetError());
      s_ctx = NULL;
      s_es1 = 0;
      if (b_eglChooseConfig(s_dpy, cfg_es2, &cfg, 1, &n) && n >= 1)
        s_ctx = b_eglCreateContext(s_dpy, cfg, NULL, ctx2);
      if (s_ctx && !b_eglMakeCurrent(s_dpy, s_surf, s_surf, s_ctx))
        s_ctx = NULL;
    }
  } else {
    s_ctx = b_eglCreateContext(s_dpy, cfg, NULL, ctx2);
    if (s_ctx && !b_eglMakeCurrent(s_dpy, s_surf, s_surf, s_ctx))
      s_ctx = NULL;
  }
  if (!s_ctx) {
    snprintf(s_err, sizeof s_err, "no GLES context, error 0x%x", (unsigned)b_eglGetError());
    debugPrintf("[egl] %s\n", s_err);
    return -1;
  }
  probe("with the context");

  int w = 0, h = 0;
  dcr_window_size(&w, &h);
  s_w = w;
  s_h = h;
  debugPrintf("[egl] GLES %d context, %dx%d%s\n", s_es1 ? 1 : 2, w, h,
              DCR_GL_MESA ? "" : " (null renderer: nothing is drawn)");
  return 0;
}

void bia2_gl_set_interval(int interval) {
  if (s_dpy)
    b_eglSwapInterval(s_dpy, interval);
}

void bia2_gl_present(void) {
  if (s_dpy && s_surf)
    b_eglSwapBuffers(s_dpy, s_surf);
}

void bia2_gl_swap(void) {
  static int first = 1;
  if (first) {
    first = 0;
    dcr_boost_first_picture();
  }
  /* The engine draws its 800x480 picture in the window; lift it to the whole
   * window before the buffer is presented. */
  bia2_scale_present();
  b_eglSwapBuffers(s_dpy, s_surf);
  dcr_boost_launch_tick();
}


