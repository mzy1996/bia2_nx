/* bia2_scale.c -- the engine renders 800x480, the window is 1280x720.
 *
 * The 1.0.4 engine is built around its 800x480 design surface: the HUD, the
 * touch coordinates and the 1024x512 LibEffects target are all in that space.
 * Told a larger size it still draws an 800x480 picture (the same behaviour
 * nova_nx measured), so the port tells it 800x480 and lifts the result to the
 * window here: copy the engine's rectangle into a texture, then draw one
 * textured quad over the whole window.
 *
 * Where the engine's rectangle sits is read back from GL_VIEWPORT, not
 * assumed. If the viewport already covers the window the pass steps aside.
 * If the engine left one of its own FBOs bound, FB 0 is bound for the copy and
 * the engine's binding is restored.
 *
 * GLES 1.1 fixed function only; the state borrowed is saved and restored.
 * MIT.
 */
#include <stdint.h>
#include <string.h>
#include <switch.h>

#include "gl_layer.h"
#include "rt_window.h"
#include "util.h"

#include "bia2.h"

typedef void (*fn_viewport)(int, int, int, int);
typedef void (*fn_flag)(unsigned);
typedef unsigned char (*fn_isen)(unsigned);
typedef void (*fn_colormask)(unsigned char, unsigned char, unsigned char, unsigned char);
typedef void (*fn_depthmask)(unsigned char);
typedef void (*fn_gen)(int, unsigned *);
typedef void (*fn_bindtex)(unsigned, unsigned);
typedef void (*fn_param)(unsigned, unsigned, int);
typedef void (*fn_teximg)(unsigned, int, int, int, int, int, unsigned, unsigned, const void *);
typedef void (*fn_copytex)(unsigned, int, int, int, int, int, int, int);
typedef void (*fn_matrixmode)(unsigned);
typedef void (*fn_void)(void);
typedef void (*fn_ortho)(float, float, float, float, float, float);
typedef void (*fn_color4f)(float, float, float, float);
typedef void (*fn_ptr)(int, unsigned, int, const void *);
typedef void (*fn_draw)(unsigned, int, int);
typedef void (*fn_getiv)(unsigned, int *);
typedef void (*fn_getboolv)(unsigned, unsigned char *);
typedef void (*fn_clear)(unsigned);
typedef void (*fn_texenv)(unsigned, unsigned, int);
typedef void (*fn_activetex)(unsigned);
typedef void (*fn_getteximv)(unsigned, unsigned, int *);
typedef void (*fn_getfloatv)(unsigned, float *);
typedef void (*fn_bindfb)(unsigned, unsigned);
typedef void (*fn_scissor)(int, int, int, int);
typedef void (*fn_teximage2d)(unsigned, int, int, int, int, int, unsigned, unsigned, const void *);

#define GL_TEXTURE_2D          0x0DE1u
#define GL_RGBA                0x1908u
#define GL_UNSIGNED_BYTE       0x1401u
#define GL_TEXTURE_MIN_FILTER  0x2801u
#define GL_TEXTURE_MAG_FILTER  0x2800u
#define GL_TEXTURE_WRAP_S      0x2802u
#define GL_TEXTURE_WRAP_T      0x2803u
#define GL_LINEAR              0x2601u
#define GL_CLAMP_TO_EDGE       0x812Fu
#define GL_TEXTURE_ENV         0x2300u
#define GL_TEXTURE_ENV_MODE    0x2200u
#define GL_REPLACE             0x1E01u
#define GL_MODULATE            0x2100u
#define GL_PROJECTION          0x1701u
#define GL_MODELVIEW           0x1700u
#define GL_DEPTH_TEST          0x0B71u
#define GL_BLEND               0x0BE2u
#define GL_ALPHA_TEST          0x0BC0u
#define GL_CULL_FACE           0x0B44u
#define GL_LIGHTING            0x0B50u
#define GL_FOG                 0x0C32u
#define GL_SCISSOR_TEST        0x0C11u
#define GL_STENCIL_TEST        0x0B90u
#define GL_DEPTH_WRITEMASK     0x0B72u
#define GL_COLOR_WRITEMASK     0x0C23u
#define GL_VIEWPORT            0x0BA2u
#define GL_FRAMEBUFFER         0x8D40u
#define GL_FRAMEBUFFER_BINDING 0x8CA6u
#define GL_VERTEX_ARRAY        0x8074u
#define GL_TEXTURE_COORD_ARRAY 0x8078u
#define GL_COLOR_ARRAY         0x8076u
#define GL_NORMAL_ARRAY        0x8075u
#define GL_TRIANGLE_STRIP      0x0005u
#define GL_FLOAT               0x1406u

static struct {
  fn_viewport viewport;
  fn_flag enable, disable, enable_client, disable_client;
  fn_isen isen;
  fn_colormask colormask;
  fn_depthmask depthmask;
  fn_gen gen;
  fn_bindtex bindtex;
  fn_param param;
  fn_copytex copytex;
  fn_teximage2d teximage2d;
  fn_matrixmode matrixmode;
  fn_void loadidentity;
  fn_ortho ortho;
  fn_color4f color4f;
  fn_ptr vertexptr, texptr;
  fn_draw draw;
  fn_getiv getiv;
  fn_getboolv getboolv;
  fn_clear clear;
  fn_texenv texenv;
  fn_activetex activetex, clientactive;
  fn_getteximv getteximv;
  fn_getfloatv getfloatv;
  fn_bindfb bindfb;
  fn_scissor scissor;
  fn_void pushmatrix, popmatrix;
} gl;

static int s_ready;
static int s_init_failed;
static unsigned s_tex;
static int s_tex_w, s_tex_h;
static int s_logged;

static int resolve(void) {
  if (s_ready)
    return 1;
  if (s_init_failed)
    return 0;
#define G(field, name) gl.field = (void *)dcr_gl_lookup(name)
  G(viewport, "glViewport");
  G(enable, "glEnable");
  G(disable, "glDisable");
  G(enable_client, "glEnableClientState");
  G(disable_client, "glDisableClientState");
  G(isen, "glIsEnabled");
  G(colormask, "glColorMask");
  G(depthmask, "glDepthMask");
  G(gen, "glGenTextures");
  G(bindtex, "glBindTexture");
  G(param, "glTexParameteri");
  G(copytex, "glCopyTexSubImage2D");
  G(teximage2d, "glTexImage2D");
  G(matrixmode, "glMatrixMode");
  G(loadidentity, "glLoadIdentity");
  G(ortho, "glOrthof");
  G(color4f, "glColor4f");
  G(vertexptr, "glVertexPointer");
  G(texptr, "glTexCoordPointer");
  G(draw, "glDrawArrays");
  G(getiv, "glGetIntegerv");
  G(getboolv, "glGetBooleanv");
  G(clear, "glClear");
  G(texenv, "glTexEnvi");
  G(activetex, "glActiveTexture");
  G(clientactive, "glClientActiveTexture");
  G(getteximv, "glGetTexEnviv");
  G(getfloatv, "glGetFloatv");
  G(bindfb, "glBindFramebufferOES");
  G(scissor, "glScissor");
  G(pushmatrix, "glPushMatrix");
  G(popmatrix, "glPopMatrix");
#undef G
  if (!gl.viewport || !gl.enable || !gl.disable || !gl.gen || !gl.bindtex || !gl.param ||
      !gl.copytex || !gl.isen || !gl.matrixmode || !gl.loadidentity || !gl.ortho || !gl.vertexptr ||
      !gl.draw || !gl.getiv || !gl.depthmask || !gl.colormask) {
    s_init_failed = 1;
    debugPrintf("[scale] GL entry points missing; the picture is left as the engine drew it\n");
    return 0;
  }
  s_ready = 1;
  return 1;
}

static void make_texture(int w, int h) {
  if (s_tex && s_tex_w == w && s_tex_h == h)
    return;
  if (!s_tex)
    gl.gen(1, &s_tex);
  gl.bindtex(GL_TEXTURE_2D, s_tex);
  if (gl.teximage2d)
    gl.teximage2d(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  gl.param(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gl.param(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gl.param(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gl.param(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  s_tex_w = w;
  s_tex_h = h;
}

extern void bia2_gl_scale_begin(void);
extern void bia2_gl_scale_end(void);

void bia2_scale_present(void) {
  if (!resolve())
    return;
  int ww = 0, wh = 0;
  dcr_window_size(&ww, &wh);
  int ew = g_bia2_cfg.engine_w, eh = g_bia2_cfg.engine_h;
  if (ww <= 0 || wh <= 0 || ew <= 0 || eh <= 0)
    return;

  int viewport[4] = {0, 0, ww, wh};
  gl.getiv(GL_VIEWPORT, viewport);
  /* The engine's own picture: a viewport near 800x480. Anything else (the
   * window, a tiny FBO) means this pass has nothing to lift. */
  const int near_w = viewport[2] >= ew * 92 / 100 && viewport[2] <= ew * 108 / 100;
  const int near_h = viewport[3] >= eh * 92 / 100 && viewport[3] <= eh * 108 / 100;
  if (!near_w || !near_h)
    return;

  /* The engine binds framebuffers through the OES names, which
   * bia2_gl_oes.c tracks for us. */
  extern unsigned bia2_gl_current_fbo(void);
  const int fbo = (int)bia2_gl_current_fbo();
  int cx = viewport[0], cy = viewport[1];
  if (cx < 0 || cy < 0 || cx + ew > ww || cy + eh > wh) {
    cx = 0;
    cy = 0;
  }

  /* The engine may leave one of its own FBOs bound (LibEffects does). The
   * copy has to come from that target, not from the window. */
  /* Save the state the scale quad borrows, including the current color and
   * the texture binding/env of unit 0. The engine renders the next frame with
   * whatever is left here; a leftover white current color or REPLACE env made
   * untextured geometry (the characters) draw pure white. */
  int active_unit = 0x84C0;
  gl.getiv(0x84E0u, &active_unit);
  if (gl.activetex)
    gl.activetex(0x84C0u);
  int tex0_binding = 0, env0 = 0, have_env = 0;
  gl.getiv(0x8069u, &tex0_binding);
  if (gl.getteximv) {
    gl.getteximv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &env0);
    have_env = 1;
  }
  float saved_color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
  if (gl.getfloatv)
    gl.getfloatv(0x0B00u, saved_color);

  if (fbo && gl.bindfb)
    gl.bindfb(GL_FRAMEBUFFER, (unsigned)fbo);
  make_texture(ew, eh);
  gl.bindtex(GL_TEXTURE_2D, s_tex);
  gl.copytex(GL_TEXTURE_2D, 0, 0, 0, cx, cy, ew, eh);
  if (gl.bindfb)
    gl.bindfb(GL_FRAMEBUFFER, 0);
  if (!s_logged) {
    s_logged = 1;
    debugPrintf("[scale] engine %dx%d at %d,%d (viewport %d,%d,%d,%d) -> window %dx%d\n", ew, eh,
                cx, cy, viewport[0], viewport[1], viewport[2], viewport[3], ww, wh);
  }

  /* Destination: the whole window (stretch) or the 5:3 rectangle centred in
   * it (aspect). */
  int dx = 0, dy = 0, dw = ww, dh = wh;
  if (g_bia2_cfg.scale_mode) {
    dh = wh;
    dw = (int)((float)wh * (float)ew / (float)eh);
    if (dw > ww) {
      dw = ww;
      dh = (int)((float)ww * (float)eh / (float)ew);
    }
    dx = (ww - dw) / 2;
    dy = (wh - dh) / 2;
    gl.disable(GL_SCISSOR_TEST);
    gl.viewport(0, 0, ww, wh);
    gl.colormask(1, 1, 1, 1);
    if (gl.clear)
      gl.clear(0x4000u);
    if (gl.scissor) {
      gl.enable(GL_SCISSOR_TEST);
      gl.scissor(dx, dy, dw, dh);
    }
  }

  /* Borrow the pipeline state. */
  unsigned char cmask[4] = {1, 1, 1, 1}, dmask = 1;
  int depth = (int)gl.isen(GL_DEPTH_TEST), blend = (int)gl.isen(GL_BLEND);
  int alpha = (int)gl.isen(GL_ALPHA_TEST), cull = (int)gl.isen(GL_CULL_FACE);
  int light = (int)gl.isen(GL_LIGHTING), fog = (int)gl.isen(GL_FOG);
  int sciss = (int)gl.isen(GL_SCISSOR_TEST), stencil = (int)gl.isen(GL_STENCIL_TEST);
  int tex2d = (int)gl.isen(GL_TEXTURE_2D);
  int client_unit = 0x84C0;
  gl.getiv(0x84E1u, &client_unit);
  int client_v = (int)gl.isen(GL_VERTEX_ARRAY), client_t = (int)gl.isen(GL_TEXTURE_COORD_ARRAY);
  int client_c = (int)gl.isen(GL_COLOR_ARRAY), client_n = (int)gl.isen(GL_NORMAL_ARRAY);
  if (gl.getboolv)
    gl.getboolv(GL_COLOR_WRITEMASK, cmask);
  {
    int dm = 0;
    gl.getiv(GL_DEPTH_WRITEMASK, &dm);
    dmask = (unsigned char)dm;
  }

  gl.viewport(0, 0, ww, wh);
  gl.disable(GL_DEPTH_TEST);
  gl.disable(GL_BLEND);
  gl.disable(GL_ALPHA_TEST);
  gl.disable(GL_CULL_FACE);
  gl.disable(GL_LIGHTING);
  gl.disable(GL_FOG);
  gl.disable(GL_SCISSOR_TEST);
  gl.disable(GL_STENCIL_TEST);
  gl.depthmask(0);
  gl.colormask(1, 1, 1, 1);

  gl.matrixmode(GL_PROJECTION);
  if (gl.pushmatrix) gl.pushmatrix();
  gl.loadidentity();
  gl.ortho(0.0f, (float)ww, 0.0f, (float)wh, -1.0f, 1.0f);
  gl.matrixmode(GL_MODELVIEW);
  if (gl.pushmatrix) gl.pushmatrix();
  gl.loadidentity();

  gl.enable(GL_TEXTURE_2D);
  if (gl.activetex)
    gl.activetex(0x84C0u);
  gl.bindtex(GL_TEXTURE_2D, s_tex);
  if (gl.texenv)
    gl.texenv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
  gl.color4f(1.0f, 1.0f, 1.0f, 1.0f);

  const float x0 = (float)dx, y0 = (float)dy;
  const float x1 = (float)(dx + dw), y1 = (float)(dy + dh);
  const float v[8] = {x0, y0, x1, y0, x0, y1, x1, y1};
  const float t[8] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
  bia2_gl_scale_begin();
  gl.vertexptr(2, GL_FLOAT, 0, v);
  if (gl.texptr)
    gl.texptr(2, GL_FLOAT, 0, t);
  gl.enable_client(GL_VERTEX_ARRAY);
  if (gl.texptr)
    gl.enable_client(GL_TEXTURE_COORD_ARRAY);
  /* The engine may have color/normal arrays enabled with no pointer; the
   * scale quad does not need them. */
  gl.disable_client(GL_COLOR_ARRAY);
  gl.disable_client(GL_NORMAL_ARRAY);
  gl.draw(GL_TRIANGLE_STRIP, 0, 4);
  bia2_gl_scale_end();

  /* Restore what the engine expects at the start of its next frame. */
  if (gl.popmatrix) {
    gl.matrixmode(GL_MODELVIEW);
    gl.popmatrix();
    gl.matrixmode(GL_PROJECTION);
    gl.popmatrix();
    gl.matrixmode(GL_MODELVIEW);
  }
  gl.viewport(viewport[0], viewport[1], viewport[2], viewport[3]);
  gl.colormask(cmask[0], cmask[1], cmask[2], cmask[3]);
  gl.depthmask(dmask);
  if (depth) gl.enable(GL_DEPTH_TEST); else gl.disable(GL_DEPTH_TEST);
  if (blend) gl.enable(GL_BLEND); else gl.disable(GL_BLEND);
  if (alpha) gl.enable(GL_ALPHA_TEST); else gl.disable(GL_ALPHA_TEST);
  if (cull) gl.enable(GL_CULL_FACE); else gl.disable(GL_CULL_FACE);
  if (light) gl.enable(GL_LIGHTING); else gl.disable(GL_LIGHTING);
  if (fog) gl.enable(GL_FOG); else gl.disable(GL_FOG);
  if (sciss) gl.enable(GL_SCISSOR_TEST); else gl.disable(GL_SCISSOR_TEST);
  if (stencil) gl.enable(GL_STENCIL_TEST); else gl.disable(GL_STENCIL_TEST);
  if (gl.texenv)
    gl.texenv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  if (client_v) gl.enable_client(GL_VERTEX_ARRAY); else gl.disable_client(GL_VERTEX_ARRAY);
  if (gl.texptr) {
    if (client_t) gl.enable_client(GL_TEXTURE_COORD_ARRAY);
    else gl.disable_client(GL_TEXTURE_COORD_ARRAY);
  }
  if (gl.activetex) gl.activetex(0x84C0u);
  gl.bindtex(GL_TEXTURE_2D, (unsigned)tex0_binding);
  if (gl.texenv && have_env)
    gl.texenv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, env0);
  if (gl.activetex) gl.activetex((unsigned)active_unit);
  if (gl.clientactive) gl.clientactive((unsigned)client_unit);
  gl.color4f(saved_color[0], saved_color[1], saved_color[2], saved_color[3]);
  if (tex2d) gl.enable(GL_TEXTURE_2D); else gl.disable(GL_TEXTURE_2D);
  if (client_c) gl.enable_client(GL_COLOR_ARRAY); else gl.disable_client(GL_COLOR_ARRAY);
  if (client_n) gl.enable_client(GL_NORMAL_ARRAY); else gl.disable_client(GL_NORMAL_ARRAY);
  if (fbo && gl.bindfb)
    gl.bindfb(GL_FRAMEBUFFER, (unsigned)fbo);
}










