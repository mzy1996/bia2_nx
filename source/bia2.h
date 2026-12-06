/* bia2.h -- shared state of the BIA2 port. MIT. */
#ifndef BIA2_H
#define BIA2_H

#include <stdint.h>

#include "jni.h"
#include "so_util.h"

typedef struct Bia2Config {
  int fps60;        /* 60 or 30 Hz present */
  int engine_w;     /* the size the engine believes it renders at (800x480) */
  int engine_h;
  int language;     /* 0 en, 1 de, 2 fr, 3 it, 4 es, 5 jp, 6 zh */
  int scale_mode;   /* 0 stretch to the window, 1 keep 5:3 with bars */
  int log_jni;
} Bia2Config;

extern Bia2Config g_bia2_cfg;
extern so_module g_bia2_mod;
extern const char *g_bia2_data_dir;
extern int g_bia2_frame_no;
extern int g_bia2_engine_ready;

/* The engine's Java classes, made in port_run. */
extern JObj *g_bia2_cls_bia2;
extern JObj *g_bia2_cls_renderer;
extern JObj *g_bia2_cls_view;
extern JObj *g_bia2_cls_media;
extern JObj *g_bia2_cls_res;

/* bia2_gl.c */
int bia2_gl_init(void);
const char *bia2_gl_error(void);
void bia2_gl_swap(void);
void bia2_gl_present(void); /* raw swap, for the intro before the engine */
void bia2_gl_set_interval(int interval);
void bia2_gl_size(int *w, int *h);

/* bia2_intro.c */
int bia2_intro_play(void);

/* bia2_scale.c */
void bia2_scale_present(void);

/* bia2_audio.c */
void bia2_audio_init(void);
void bia2_audio_frame(void);
void bia2_audio_shutdown(void);

/* bia2_input.c */
void bia2_input_init(void);
void bia2_input_poll(void);

/* bia2_jni.c */
void bia2_jni_classes(void);

/* Called by the JNI handlers when the game's Quit is confirmed. */
void bia2_request_exit(void);

#endif /* BIA2_H */


