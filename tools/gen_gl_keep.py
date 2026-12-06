import subprocess, sys, os

so = sys.argv[1]
out = sys.argv[2]
nm = r"C:\devkitPro\devkitARM\bin\arm-none-eabi-nm.exe"
txt = subprocess.check_output([nm, "-D", "-u", so], text=True, errors="replace")
names = sorted({ln.split()[-1] for ln in txt.splitlines() if ln.split() and ln.split()[-1].startswith("gl") and "OES" not in ln.split()[-1]})
extras = """glGenFramebuffers glBindFramebuffer glDeleteFramebuffers glCheckFramebufferStatus
glFramebufferTexture2D glFramebufferRenderbuffer glGetFramebufferAttachmentParameteriv
glGenRenderbuffers glBindRenderbuffer glDeleteRenderbuffers glRenderbufferStorage
glCopyTexSubImage2D glGetBooleanv""".split()
names = sorted(set(names) | set(extras))
lines = []
lines.append("/* bia2_gl_keep.c -- GENERATED: keeps the GLES 1 entry points libbia2.so")
lines.append(" * imports from being garbage-collected out of libGLESv1_CM.a. The engine")
lines.append(" * binds them at run time through eglGetProcAddress, so the linker sees no")
lines.append(" * reference; this live table is that reference. */")
lines.append("#include <stddef.h>")
lines.append("")
for i, n in enumerate(names):
    lines.append(f'extern char g_gl_{i}[] __asm__("{n}");')
lines.append("")
lines.append("const char *const bia2_gl_names[] = {")
for n in names:
    lines.append(f'    "{n}",')
lines.append("};")
lines.append("")
lines.append("void *const bia2_gl_funcs[] = {")
for i, n in enumerate(names):
    lines.append(f"    g_gl_{i},")
lines.append("};")
lines.append("const int bia2_gl_keep_count = (int)(sizeof bia2_gl_funcs / sizeof bia2_gl_funcs[0]);")
lines.append("")
open(out, "w", encoding="utf-8").write("\n".join(lines))
print(f"{len(names)} GL names -> {out}")


