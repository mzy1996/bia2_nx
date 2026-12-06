/* bia2_gl_keep.c -- GENERATED: keeps the GLES 1 entry points libbia2.so
 * imports from being garbage-collected out of libGLESv1_CM.a. The engine
 * binds them at run time through eglGetProcAddress, so the linker sees no
 * reference; this live table is that reference. */
#include <stddef.h>

extern char g_gl_0[] __asm__("glActiveTexture");
extern char g_gl_1[] __asm__("glAlphaFunc");
extern char g_gl_2[] __asm__("glAlphaFuncx");
extern char g_gl_3[] __asm__("glBindFramebuffer");
extern char g_gl_4[] __asm__("glBindRenderbuffer");
extern char g_gl_5[] __asm__("glBindTexture");
extern char g_gl_6[] __asm__("glBlendFunc");
extern char g_gl_7[] __asm__("glCheckFramebufferStatus");
extern char g_gl_8[] __asm__("glClear");
extern char g_gl_9[] __asm__("glClearColor");
extern char g_gl_10[] __asm__("glClearDepthf");
extern char g_gl_11[] __asm__("glClientActiveTexture");
extern char g_gl_12[] __asm__("glColor4f");
extern char g_gl_13[] __asm__("glColorPointer");
extern char g_gl_14[] __asm__("glCompressedTexImage2D");
extern char g_gl_15[] __asm__("glCopyTexSubImage2D");
extern char g_gl_16[] __asm__("glCullFace");
extern char g_gl_17[] __asm__("glDeleteFramebuffers");
extern char g_gl_18[] __asm__("glDeleteRenderbuffers");
extern char g_gl_19[] __asm__("glDeleteTextures");
extern char g_gl_20[] __asm__("glDepthFunc");
extern char g_gl_21[] __asm__("glDepthMask");
extern char g_gl_22[] __asm__("glDepthRangef");
extern char g_gl_23[] __asm__("glDisable");
extern char g_gl_24[] __asm__("glDisableClientState");
extern char g_gl_25[] __asm__("glDrawArrays");
extern char g_gl_26[] __asm__("glDrawElements");
extern char g_gl_27[] __asm__("glEnable");
extern char g_gl_28[] __asm__("glEnableClientState");
extern char g_gl_29[] __asm__("glFlush");
extern char g_gl_30[] __asm__("glFogf");
extern char g_gl_31[] __asm__("glFogfv");
extern char g_gl_32[] __asm__("glFramebufferRenderbuffer");
extern char g_gl_33[] __asm__("glFramebufferTexture2D");
extern char g_gl_34[] __asm__("glFrontFace");
extern char g_gl_35[] __asm__("glFrustumf");
extern char g_gl_36[] __asm__("glGenFramebuffers");
extern char g_gl_37[] __asm__("glGenRenderbuffers");
extern char g_gl_38[] __asm__("glGenTextures");
extern char g_gl_39[] __asm__("glGetBooleanv");
extern char g_gl_40[] __asm__("glGetError");
extern char g_gl_41[] __asm__("glGetFloatv");
extern char g_gl_42[] __asm__("glGetFramebufferAttachmentParameteriv");
extern char g_gl_43[] __asm__("glGetIntegerv");
extern char g_gl_44[] __asm__("glHint");
extern char g_gl_45[] __asm__("glIsEnabled");
extern char g_gl_46[] __asm__("glLoadIdentity");
extern char g_gl_47[] __asm__("glMaterialf");
extern char g_gl_48[] __asm__("glMaterialfv");
extern char g_gl_49[] __asm__("glMatrixMode");
extern char g_gl_50[] __asm__("glMultMatrixf");
extern char g_gl_51[] __asm__("glOrthof");
extern char g_gl_52[] __asm__("glPixelStorei");
extern char g_gl_53[] __asm__("glPopMatrix");
extern char g_gl_54[] __asm__("glPushMatrix");
extern char g_gl_55[] __asm__("glReadPixels");
extern char g_gl_56[] __asm__("glRenderbufferStorage");
extern char g_gl_57[] __asm__("glRotatef");
extern char g_gl_58[] __asm__("glScalef");
extern char g_gl_59[] __asm__("glShadeModel");
extern char g_gl_60[] __asm__("glTexCoordPointer");
extern char g_gl_61[] __asm__("glTexEnvfv");
extern char g_gl_62[] __asm__("glTexEnvi");
extern char g_gl_63[] __asm__("glTexEnvx");
extern char g_gl_64[] __asm__("glTexImage2D");
extern char g_gl_65[] __asm__("glTexParameterf");
extern char g_gl_66[] __asm__("glTexParameteri");
extern char g_gl_67[] __asm__("glTexParameterx");
extern char g_gl_68[] __asm__("glTranslatef");
extern char g_gl_69[] __asm__("glVertexPointer");
extern char g_gl_70[] __asm__("glViewport");

const char *const bia2_gl_names[] = {
    "glActiveTexture",
    "glAlphaFunc",
    "glAlphaFuncx",
    "glBindFramebuffer",
    "glBindRenderbuffer",
    "glBindTexture",
    "glBlendFunc",
    "glCheckFramebufferStatus",
    "glClear",
    "glClearColor",
    "glClearDepthf",
    "glClientActiveTexture",
    "glColor4f",
    "glColorPointer",
    "glCompressedTexImage2D",
    "glCopyTexSubImage2D",
    "glCullFace",
    "glDeleteFramebuffers",
    "glDeleteRenderbuffers",
    "glDeleteTextures",
    "glDepthFunc",
    "glDepthMask",
    "glDepthRangef",
    "glDisable",
    "glDisableClientState",
    "glDrawArrays",
    "glDrawElements",
    "glEnable",
    "glEnableClientState",
    "glFlush",
    "glFogf",
    "glFogfv",
    "glFramebufferRenderbuffer",
    "glFramebufferTexture2D",
    "glFrontFace",
    "glFrustumf",
    "glGenFramebuffers",
    "glGenRenderbuffers",
    "glGenTextures",
    "glGetBooleanv",
    "glGetError",
    "glGetFloatv",
    "glGetFramebufferAttachmentParameteriv",
    "glGetIntegerv",
    "glHint",
    "glIsEnabled",
    "glLoadIdentity",
    "glMaterialf",
    "glMaterialfv",
    "glMatrixMode",
    "glMultMatrixf",
    "glOrthof",
    "glPixelStorei",
    "glPopMatrix",
    "glPushMatrix",
    "glReadPixels",
    "glRenderbufferStorage",
    "glRotatef",
    "glScalef",
    "glShadeModel",
    "glTexCoordPointer",
    "glTexEnvfv",
    "glTexEnvi",
    "glTexEnvx",
    "glTexImage2D",
    "glTexParameterf",
    "glTexParameteri",
    "glTexParameterx",
    "glTranslatef",
    "glVertexPointer",
    "glViewport",
};

void *const bia2_gl_funcs[] = {
    g_gl_0,
    g_gl_1,
    g_gl_2,
    g_gl_3,
    g_gl_4,
    g_gl_5,
    g_gl_6,
    g_gl_7,
    g_gl_8,
    g_gl_9,
    g_gl_10,
    g_gl_11,
    g_gl_12,
    g_gl_13,
    g_gl_14,
    g_gl_15,
    g_gl_16,
    g_gl_17,
    g_gl_18,
    g_gl_19,
    g_gl_20,
    g_gl_21,
    g_gl_22,
    g_gl_23,
    g_gl_24,
    g_gl_25,
    g_gl_26,
    g_gl_27,
    g_gl_28,
    g_gl_29,
    g_gl_30,
    g_gl_31,
    g_gl_32,
    g_gl_33,
    g_gl_34,
    g_gl_35,
    g_gl_36,
    g_gl_37,
    g_gl_38,
    g_gl_39,
    g_gl_40,
    g_gl_41,
    g_gl_42,
    g_gl_43,
    g_gl_44,
    g_gl_45,
    g_gl_46,
    g_gl_47,
    g_gl_48,
    g_gl_49,
    g_gl_50,
    g_gl_51,
    g_gl_52,
    g_gl_53,
    g_gl_54,
    g_gl_55,
    g_gl_56,
    g_gl_57,
    g_gl_58,
    g_gl_59,
    g_gl_60,
    g_gl_61,
    g_gl_62,
    g_gl_63,
    g_gl_64,
    g_gl_65,
    g_gl_66,
    g_gl_67,
    g_gl_68,
    g_gl_69,
    g_gl_70,
};
const int bia2_gl_keep_count = (int)(sizeof bia2_gl_funcs / sizeof bia2_gl_funcs[0]);
