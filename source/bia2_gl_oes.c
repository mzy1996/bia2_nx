/* bia2_gl_oes.c -- the GL entry points Mesa does not provide under the names
 * this 2010 engine imports, plus ATC textures.
 *
 * libbia2.so asks for the OES framebuffer object API (Mesa exposes the core
 * ES 2 names) and uploads ATC compressed textures (no Switch GPU has ATC).
 * Every gl* lookup goes through port_gl_wrap (gl_layer.h), so both are
 * answered here without touching the engine image.
 *
 * The OES wrappers are nova_nx's (the other GLES 1.1 port); the ATC decode is
 * bia2_atc.c. MIT.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gl_layer.h"
#include "util.h"

#include "bia2.h"
#include "bia2_atc.h"

typedef unsigned GLenum;
typedef int GLint;
typedef int GLsizei;
typedef unsigned GLuint;
typedef unsigned char GLboolean;

#define GL_TEXTURE_2D     0x0DE1u
#define GL_RGBA           0x1908u
#define GL_UNSIGNED_BYTE  0x1401u
#define GL_EXTENSIONS     0x1F03u

#define GL_ATC_RGB_AMD                    0x8C92u
#define GL_ATC_RGBA_EXPLICIT_ALPHA_AMD     0x8C93u
#define GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD 0x87EEu

#define GL_FRAMEBUFFER_OES          0x8D40u
#define GL_RENDERBUFFER_OES         0x8D41u

/* Mesa's own entry point, NOT dcr_gl_lookup/b_eglGetProcAddress: those run
 * the name through port_gl_wrap, which would hand this file its own wrapper
 * back and recurse. */
extern void *eglGetProcAddress(const char *name);
extern const char *const bia2_gl_names[];
extern void *const bia2_gl_funcs[];
extern const int bia2_gl_keep_count;

/* eglGetProcAddress does not answer every GLES 1 name on hardware (the
 * linked archive does). Fall back to the kept symbol table. */
static void *real(const char *name) {
  /* Prefer the linked GLES 1 implementation: eglGetProcAddress may return a
   * GLES 2 stub for these names, which silently does nothing. */
  for (int i = 0; i < bia2_gl_keep_count; i++)
    if (!strcmp(name, bia2_gl_names[i]))
      return bia2_gl_funcs[i];
  return eglGetProcAddress(name);
}

/* --------------------------------------------------------------- OES FBO */
static void (*r_gen_fb)(GLsizei, GLuint *);
static void (*r_bind_fb)(GLenum, GLuint);
static void (*r_del_fb)(GLsizei, const GLuint *);
static GLenum (*r_check_fb)(GLenum);
static void (*r_fb_tex)(GLenum, GLenum, GLenum, GLuint, GLint);
static void (*r_fb_rb)(GLenum, GLenum, GLenum, GLuint);
static void (*r_fb_param)(GLenum, GLenum, GLenum, GLint *);
static void (*r_gen_rb)(GLsizei, GLuint *);
static void (*r_bind_rb)(GLenum, GLuint);
static void (*r_del_rb)(GLsizei, const GLuint *);
static void (*r_rb_storage)(GLenum, GLenum, GLsizei, GLsizei);

static void resolve_oes(void) {
  if (r_gen_fb)
    return;
  r_gen_fb = real("glGenFramebuffersOES"); if (!r_gen_fb) r_gen_fb = real("glGenFramebuffers");
  r_bind_fb = real("glBindFramebufferOES"); if (!r_bind_fb) r_bind_fb = real("glBindFramebuffer");
  r_del_fb = real("glDeleteFramebuffersOES"); if (!r_del_fb) r_del_fb = real("glDeleteFramebuffers");
  r_check_fb = real("glCheckFramebufferStatusOES"); if (!r_check_fb) r_check_fb = real("glCheckFramebufferStatus");
  r_fb_tex = real("glFramebufferTexture2DOES"); if (!r_fb_tex) r_fb_tex = real("glFramebufferTexture2D");
  r_fb_rb = real("glFramebufferRenderbufferOES"); if (!r_fb_rb) r_fb_rb = real("glFramebufferRenderbuffer");
  r_fb_param = real("glGetFramebufferAttachmentParameterivOES"); if (!r_fb_param) r_fb_param = real("glGetFramebufferAttachmentParameteriv");
  r_gen_rb = real("glGenRenderbuffersOES"); if (!r_gen_rb) r_gen_rb = real("glGenRenderbuffers");
  r_bind_rb = real("glBindRenderbufferOES"); if (!r_bind_rb) r_bind_rb = real("glBindRenderbuffer");
  r_del_rb = real("glDeleteRenderbuffersOES"); if (!r_del_rb) r_del_rb = real("glDeleteRenderbuffers");
  r_rb_storage = real("glRenderbufferStorageOES"); if (!r_rb_storage) r_rb_storage = real("glRenderbufferStorage");
  debugPrintf("[gl] OES FBO -> core: gen %p bind %p check %p tex %p rb %p storage %p\n",
              (void *)r_gen_fb, (void *)r_bind_fb, (void *)r_check_fb, (void *)r_fb_tex,
              (void *)r_fb_rb, (void *)r_rb_storage);
}

static void w_gen_fb(GLsizei n, GLuint *ids) { resolve_oes(); if (r_gen_fb) r_gen_fb(n, ids); }
static unsigned s_cur_fbo;
unsigned bia2_gl_current_fbo(void) { return s_cur_fbo; }
static void w_bind_fb(GLenum t, GLuint fb) {
  resolve_oes();
  if (t == GL_FRAMEBUFFER_OES)
    s_cur_fbo = fb;
  if (r_bind_fb)
    r_bind_fb(t, fb);
}
static void w_del_fb(GLsizei n, const GLuint *ids) { resolve_oes(); if (r_del_fb) r_del_fb(n, ids); }
static GLenum w_check_fb(GLenum t) { resolve_oes(); return r_check_fb ? r_check_fb(t) : 0x8CD5u; }
static void w_fb_tex(GLenum t, GLenum a, GLenum tt, GLuint tex, GLint l) {
  resolve_oes(); if (r_fb_tex) r_fb_tex(t, a, tt, tex, l);
}
static void w_fb_rb(GLenum t, GLenum a, GLenum rt, GLuint rb) {
  resolve_oes(); if (r_fb_rb) r_fb_rb(t, a, rt, rb);
}
static void w_fb_param(GLenum t, GLenum a, GLenum p, GLint *v) {
  resolve_oes(); if (r_fb_param) r_fb_param(t, a, p, v);
}
static void w_gen_rb(GLsizei n, GLuint *ids) { resolve_oes(); if (r_gen_rb) r_gen_rb(n, ids); }
static void w_bind_rb(GLenum t, GLuint rb) { resolve_oes(); if (r_bind_rb) r_bind_rb(t, rb); }
static void w_del_rb(GLsizei n, const GLuint *ids) { resolve_oes(); if (r_del_rb) r_del_rb(n, ids); }
static void w_rb_storage(GLenum t, GLenum f, GLsizei w, GLsizei h) {
  resolve_oes(); if (r_rb_storage) r_rb_storage(t, f, w, h);
}

/* ------------------------------------------------------- desktop leftovers
 * The engine tests/disables GL_DOUBLEBUFFER (0x0C32), a desktop-GL enum that
 * GLES 1 does not have. Mesa raises GL_INVALID_ENUM on every frame; answer it
 * locally instead. */
static unsigned char (*r_isen)(unsigned);
static void (*r_enable)(unsigned);
static void (*r_disable)(unsigned);
static unsigned char w_is_enabled(unsigned pname) {
  if (pname == 0x0C32u)
    return 0;
  if (!r_isen)
    r_isen = real("glIsEnabled");
  return r_isen ? r_isen(pname) : 0;
}
static void w_enable(unsigned pname) {
  if (pname == 0x0C32u)
    return;
  if (!r_enable)
    r_enable = real("glEnable");
  if (r_enable)
    r_enable(pname);
}
static void w_disable(unsigned pname) {
  if (pname == 0x0C32u)
    return;
  if (!r_disable)
    r_disable = real("glDisable");
  if (r_disable)
    r_disable(pname);
}
/* ---------------------------------------------------- NULL client arrays
 * The 1.0.4 engine has a few draw paths that set a pointer to NULL (it was
 * written against Adreno's driver, which tolerated it). Mesa's nvc0 scratch
 * copy dereferences it; substitute a zero page so the draw is degenerate
 * instead of a data abort. */
static unsigned char s_zero_array[1 << 20];
static int s_null_logged;

static const void *guard_array(const char *what, const void *ptr) {
  if (ptr)
    return ptr;
  if (s_null_logged++ < 8)
    debugPrintf("[gl] %s(NULL): using a zero array\n", what);
  return s_zero_array;
}
/* --------------------------------------------------- client array state
 * The scale pass draws one quad with glVertexPointer/glTexCoordPointer. Those
 * calls would overwrite whatever arrays the engine had set, and GLES 1 has no
 * query for a pointer's size/type/stride. The wrappers below remember them so
 * bia2_scale.c can put the engine's state back. */
typedef struct {
  int size;
  unsigned type;
  int stride;
  const void *ptr;
} SavedArray;

static SavedArray s_saved_vertex, s_saved_color;
static SavedArray s_saved_texcoord[4];
static int s_client_unit;
static int s_in_scale;
static void (*r_vertexptr)(int, unsigned, int, const void *);
static void (*r_texcoordptr)(int, unsigned, int, const void *);
static void (*r_colorptr)(int, unsigned, int, const void *);
static void (*r_normalptr)(unsigned, int, const void *);
static void (*r_clientactive)(unsigned);

static void set_client_unit(unsigned unit) {
  if (!r_clientactive)
    r_clientactive = real("glClientActiveTexture");
  if (r_clientactive)
    r_clientactive(unit);
}

void bia2_gl_scale_begin(void) { s_in_scale = 1; }
void bia2_gl_scale_end(void) {
  s_in_scale = 0;
  if (r_vertexptr)
    r_vertexptr(s_saved_vertex.size ? s_saved_vertex.size : 3,
                s_saved_vertex.type ? s_saved_vertex.type : 0x1406u, s_saved_vertex.stride,
                s_saved_vertex.ptr ? s_saved_vertex.ptr : s_zero_array);
  if (r_texcoordptr) {
    const int back = s_client_unit;
    for (int u = 0; u < 4; u++) {
      set_client_unit(0x84C0u + (unsigned)u);
      const SavedArray *a = &s_saved_texcoord[u];
      r_texcoordptr(a->size ? a->size : 2, a->type ? a->type : 0x1406u, a->stride,
                    a->ptr ? a->ptr : s_zero_array);
    }
    set_client_unit(0x84C0u + (unsigned)back);
  }
  if (r_colorptr)
    r_colorptr(s_saved_color.size ? s_saved_color.size : 4,
               s_saved_color.type ? s_saved_color.type : 0x1401u, s_saved_color.stride,
               s_saved_color.ptr ? s_saved_color.ptr : s_zero_array);
}

static void w_vertex_pointer(int size, unsigned type, int stride, const void *ptr) {
  ptr = guard_array("glVertexPointer", ptr);
  if (!r_vertexptr)
    r_vertexptr = real("glVertexPointer");
  static int logged;
  if (logged++ == 0)
    debugPrintf("[gl] glVertexPointer real %p, engine ptr %p\n", (void *)r_vertexptr, ptr);
  if (!s_in_scale) {
    s_saved_vertex.size = size;
    s_saved_vertex.type = type;
    s_saved_vertex.stride = stride;
    s_saved_vertex.ptr = ptr;
  }
  if (r_vertexptr)
    r_vertexptr(size, type, stride, ptr);
}

static void w_texcoord_pointer(int size, unsigned type, int stride, const void *ptr) {
  ptr = guard_array("glTexCoordPointer", ptr);
  if (!r_texcoordptr)
    r_texcoordptr = real("glTexCoordPointer");
  if (!s_in_scale) {
    SavedArray *a = &s_saved_texcoord[s_client_unit & 3];
    a->size = size;
    a->type = type;
    a->stride = stride;
    a->ptr = ptr;
  }
  if (r_texcoordptr)
    r_texcoordptr(size, type, stride, ptr);
}

/* Re-apply the last client array state before a draw. Some engine paths set
 * arrays once and draw many times; this also repairs a state that a lost call
 * left at NULL. */
static void apply_client_arrays(void) {
  /* Every array Mesa's nvc0 user-vbuf path may copy needs a non-NULL pointer.
   * The engine can enable an array and never set it (it relied on Adreno). */
  if (!s_saved_vertex.ptr) {
    s_saved_vertex.size = 3;
    s_saved_vertex.type = 0x1406u; /* GL_FLOAT */
    s_saved_vertex.stride = 0;
    s_saved_vertex.ptr = s_zero_array;
    if (s_null_logged++ < 8)
      debugPrintf("[gl] draw with no vertex array: using a zero array\n");
  }
  if (!s_saved_color.ptr) {
    s_saved_color.size = 4;
    s_saved_color.type = 0x1401u; /* GL_UNSIGNED_BYTE */
    s_saved_color.stride = 0;
    s_saved_color.ptr = s_zero_array;
  }
  if (!r_vertexptr)
    r_vertexptr = real("glVertexPointer");
  if (!r_texcoordptr)
    r_texcoordptr = real("glTexCoordPointer");
  if (!r_colorptr)
    r_colorptr = real("glColorPointer");
  if (!r_normalptr)
    r_normalptr = real("glNormalPointer");
  if (r_vertexptr)
    r_vertexptr(s_saved_vertex.size, s_saved_vertex.type, s_saved_vertex.stride,
                s_saved_vertex.ptr);
  if (r_texcoordptr) {
    const int back = s_client_unit;
    for (int u = 0; u < 4; u++) {
      SavedArray *a = &s_saved_texcoord[u];
      if (!a->ptr) {
        a->size = 2;
        a->type = 0x1406u;
        a->stride = 0;
        a->ptr = s_zero_array;
      }
      set_client_unit(0x84C0u + (unsigned)u);
      r_texcoordptr(a->size, a->type, a->stride, a->ptr);
    }
    set_client_unit(0x84C0u + (unsigned)back);
  }
  if (r_colorptr)
    r_colorptr(s_saved_color.size, s_saved_color.type, s_saved_color.stride, s_saved_color.ptr);
  if (r_normalptr)
    r_normalptr(0x1406u, 0, s_zero_array);
}

static void (*r_drawarrays)(unsigned, int, int);
static void w_draw_arrays(unsigned mode, int first, int count) {
  if (!s_in_scale)
    apply_client_arrays();
  static int logged;
  if (logged++ < 6)
    debugPrintf("[gl] glDrawArrays(%u, %d, %d), vertex %p size %d\n", mode, first, count,
                s_saved_vertex.ptr, s_saved_vertex.size);
  if (!r_drawarrays)
    r_drawarrays = real("glDrawArrays");
  if (r_drawarrays)
    r_drawarrays(mode, first, count);
}
static void (*r_drawelements)(unsigned, int, unsigned, const void *);
static void w_draw_elements(unsigned mode, int count, unsigned type, const void *indices) {
  indices = guard_array("glDrawElements", indices);
  if (!s_in_scale)
    apply_client_arrays();
  if (!r_drawelements)
    r_drawelements = real("glDrawElements");
  if (r_drawelements)
    r_drawelements(mode, count, type, indices);
}

static void w_client_active_texture(unsigned unit) {
  s_client_unit = (int)((unit - 0x84C0u) & 3u);
  if (!r_clientactive)
    r_clientactive = real("glClientActiveTexture");
  if (r_clientactive)
    r_clientactive(unit);
}

static void w_color_pointer(int size, unsigned type, int stride, const void *ptr) {
  ptr = guard_array("glColorPointer", ptr);
  if (!r_colorptr)
    r_colorptr = real("glColorPointer");
  if (!s_in_scale) {
    s_saved_color.size = size;
    s_saved_color.type = type;
    s_saved_color.stride = stride;
    s_saved_color.ptr = ptr;
  }
  if (r_colorptr)
    r_colorptr(size, type, stride, ptr);
}
/* ------------------------------------------------------------------ ATC */
static void (*r_teximg)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum,
                        const void *);
static void (*r_genmip)(GLenum);
static void (*r_texparami)(GLenum, GLenum, GLint);
static void (*r_compressed)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLint, GLsizei,
                            const void *);
static GLenum (*r_geterror)(void);
static unsigned long s_atc_count;
static int s_atc_fail_logged;
static int s_dxt_fail_logged;
static char s_ext[4096];
static const unsigned char *w_get_string(GLenum name);

static void w_compressed_tex_image(GLenum target, GLint level, GLenum ifmt, GLsizei w, GLsizei h,
                                   GLint border, GLsizei image_size, const void *data) {
  if (ifmt == GL_ATC_RGB_AMD || ifmt == GL_ATC_RGBA_EXPLICIT_ALPHA_AMD ||
      ifmt == GL_ATC_RGBA_INTERPOLATED_ALPHA_AMD) {
    const int kind = ifmt == GL_ATC_RGB_AMD ? 0 : ifmt == GL_ATC_RGBA_EXPLICIT_ALPHA_AMD ? 1 : 2;
    const int lw = w > 0 ? w >> level : 0, lh = h > 0 ? h >> level : 0;
    if (lw > 0 && lh > 0 && data && image_size > 0) {
      if (!r_compressed)
        r_compressed = real("glCompressedTexImage2D");
      if (!r_geterror)
        r_geterror = real("glGetError");
      const size_t blocks = (size_t)((lw + 3) / 4) * (size_t)((lh + 3) / 4);
      const size_t block = kind == 0 ? 8u : 16u;
      if (r_compressed && image_size >= (GLsizei)(blocks * block)) {
        uint8_t *out = (uint8_t *)malloc(blocks * block);
        if (out && bia2_atc_to_dxt((const uint8_t *)data, (size_t)image_size, lw, lh, kind, out) == 0) {
          const GLenum fmt = kind == 0 ? 0x83F0u : kind == 1 ? 0x83F2u : 0x83F3u;
          /* Try DXT first: 4/8 bpp instead of RGBA's 32. If the driver has no
           * S3TC the upload raises GL_INVALID_ENUM and we fall back to RGBA. */
          if (r_geterror)
            while (r_geterror() != 0) {
            }
          r_compressed(target, level, fmt, lw, lh, border, (GLsizei)(blocks * block), out);
          const GLenum err = r_geterror ? r_geterror() : 0;
          if (err == 0) {
            if (s_atc_count++ == 0)
              debugPrintf("[atc] first texture: %dx%d level %d format 0x%x -> %s (%d bytes)\n", w,
                          h, level, ifmt, kind == 0 ? "DXT1" : kind == 1 ? "DXT3" : "DXT5",
                          image_size);
            free(out);
            return;
          }
          if (!s_dxt_fail_logged) {
            s_dxt_fail_logged = 1;
            debugPrintf("[atc] DXT rejected (GL error 0x%x); uploading RGBA instead\n", err);
          }
        }
        free(out);
      }
      /* No S3TC (or the transcode failed): upload RGBA. This multiplies the
       * texture memory by 4-8; the log line says so. */
      uint8_t *rgba = (uint8_t *)malloc((size_t)lw * (size_t)lh * 4u);
      if (rgba && bia2_atc_decode((const uint8_t *)data, (size_t)image_size, lw, lh, kind, rgba) == 0) {
        if (!r_teximg)
          r_teximg = real("glTexImage2D");
        if (r_teximg) {
          r_teximg(target, level, GL_RGBA, lw, lh, border, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
          /* The engine may set a mipmap min-filter; without levels above 0
           * the texture is incomplete and samples as white. */
          if (level == 0) {
            if (!r_genmip) {
              r_genmip = real("glGenerateMipmap");
              if (!r_genmip)
                r_genmip = real("glGenerateMipmapOES");
            }
            if (r_genmip)
              r_genmip(target);
            /* A single-level RGBA texture with a mipmap min-filter is
             * incomplete (samples white). Keep it complete even if the
             * driver has no glGenerateMipmap. */
            if (!r_texparami)
              r_texparami = real("glTexParameteri");
            if (r_texparami)
              r_texparami(target, 0x2801u /* GL_TEXTURE_MIN_FILTER */, 0x2601u /* GL_LINEAR */);
          }
          if (s_atc_count++ == 0)
            debugPrintf("[atc] first texture: %dx%d level %d format 0x%x -> RGBA (no S3TC)\n", w,
                        h, level, ifmt);
        }
      } else if (!s_atc_fail_logged) {
        s_atc_fail_logged = 1;
        debugPrintf("[atc] decode failed: %dx%d level %d format 0x%x, %d bytes\n", w, h, level,
                    ifmt, image_size);
      }
      free(rgba);
      return;
    }
  }
  if (!r_compressed)
    r_compressed = real("glCompressedTexImage2D");
  if (r_compressed)
    r_compressed(target, level, ifmt, w, h, border, image_size, data);
}

/* The engine asks the driver which compressed formats exist. Declaring ATC is
 * what makes it hand ATC data to glCompressedTexImage2D; without it the
 * engine falls back to raw/PVRTC names the cache does not contain. */
static const unsigned char *(*r_getstring)(GLenum);

static const unsigned char *w_get_string(GLenum name) {
  if (!r_getstring)
    r_getstring = real("glGetString");
  const unsigned char *s = r_getstring ? r_getstring(name) : NULL;
  if (name != GL_EXTENSIONS || !s)
    return s;
  if (!s_ext[0]) {
    snprintf(s_ext, sizeof s_ext, "%s GL_AMD_compressed_ATC_texture", (const char *)s);
    debugPrintf("[gl] extensions: %.240s...\n", s_ext);
  }
  return (const unsigned char *)s_ext;
}

/* -------------------------------------------------------------- the hook */
/* bia2_gl_keep.c: the same names, bound to the linked GLES 1 functions. If
 * eglGetProcAddress has no answer before a context exists, the engine still
 * gets a callable address. */
extern const char *const bia2_gl_names[];
extern void *const bia2_gl_funcs[];
extern const int bia2_gl_keep_count;

uintptr_t port_gl_wrap(const char *name, uintptr_t real_fn) {
  if (!strcmp(name, "glGenFramebuffersOES")) return (uintptr_t)w_gen_fb;
  if (!strcmp(name, "glBindFramebufferOES")) return (uintptr_t)w_bind_fb;
  if (!strcmp(name, "glDeleteFramebuffersOES")) return (uintptr_t)w_del_fb;
  if (!strcmp(name, "glCheckFramebufferStatusOES")) return (uintptr_t)w_check_fb;
  if (!strcmp(name, "glFramebufferTexture2DOES")) return (uintptr_t)w_fb_tex;
  if (!strcmp(name, "glFramebufferRenderbufferOES")) return (uintptr_t)w_fb_rb;
  if (!strcmp(name, "glGetFramebufferAttachmentParameterivOES")) return (uintptr_t)w_fb_param;
  if (!strcmp(name, "glGenRenderbuffersOES")) return (uintptr_t)w_gen_rb;
  if (!strcmp(name, "glBindRenderbufferOES")) return (uintptr_t)w_bind_rb;
  if (!strcmp(name, "glDeleteRenderbuffersOES")) return (uintptr_t)w_del_rb;
  if (!strcmp(name, "glRenderbufferStorageOES")) return (uintptr_t)w_rb_storage;
  if (!strcmp(name, "glVertexPointer")) return (uintptr_t)w_vertex_pointer;
  if (!strcmp(name, "glTexCoordPointer")) return (uintptr_t)w_texcoord_pointer;
  if (!strcmp(name, "glColorPointer")) return (uintptr_t)w_color_pointer;
  if (!strcmp(name, "glClientActiveTexture")) return (uintptr_t)w_client_active_texture;
  if (!strcmp(name, "glDrawArrays")) return (uintptr_t)w_draw_arrays;
  if (!strcmp(name, "glDrawElements")) return (uintptr_t)w_draw_elements;
  if (!strcmp(name, "glIsEnabled")) return (uintptr_t)w_is_enabled;
  if (!strcmp(name, "glEnable")) return (uintptr_t)w_enable;
  if (!strcmp(name, "glDisable")) return (uintptr_t)w_disable;
  if (!strcmp(name, "glCompressedTexImage2D")) return (uintptr_t)w_compressed_tex_image;
  if (!strcmp(name, "glGetString")) return (uintptr_t)w_get_string;
  /* Prefer the linked GLES 1 entry point for every core name: eglGetProcAddress
   * before a context exists may hand out an ES 2 stub, and this engine has no
   * ES 2 path. */
  for (int i = 0; i < bia2_gl_keep_count; i++)
    if (!strcmp(name, bia2_gl_names[i]))
      return (uintptr_t)bia2_gl_funcs[i];
  (void)real_fn;
  return 0;
}





















