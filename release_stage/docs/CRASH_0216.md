# Hardware crash, build 2026-12-06 02:16

`crash.log` showed two data aborts in `memcpy` (`bia2_nx+0x51246c`), reached
from Mesa's `nouveau_scratch_data` / `nvc0_update_user_vbufs_shared` during a
`glDrawElements`. The source register was 0: a NULL client array pointer.

Two causes were addressed in build 0226:

* The 800x480 scale pass calls `glVertexPointer`/`glTexCoordPointer` for its
  quad and did not put the engine's arrays back. GLES 1 has no query for a
  pointer's size/type/stride, so `bia2_gl_oes.c` now records them and
  `bia2_scale.c` restores them around the draw.
* The engine has draw paths that pass NULL for a client array (written for
  Adreno). `glVertexPointer`, `glTexCoordPointer`, `glColorPointer` and
  `glDrawElements` now replace NULL with a zero page. Each is logged once as
  `[gl] gl... (NULL): using a zero array`.

`GL_DOUBLEBUFFER` (a desktop enum the engine tests every frame) is also
answered locally, so the 33 `GL_INVALID_ENUM` lines disappear.

## Follow-up: build 0249

The 0226 wrappers called `eglGetProcAddress` for the real entry point. On
hardware that returns NULL for several GLES 1 names (`glVertexPointer` among
them), so the wrappers silently did nothing -- the engine's vertex pointer
stayed at 0 and Mesa copied from NULL. 0249 falls back to the linked
`bia2_gl_funcs[]` table when `eglGetProcAddress` has no answer, so the real
GLES 1 function is always called.

## Build 0256

0249 still asked `eglGetProcAddress` first and used the linked table only when
it returned NULL. On hardware it returns a non-NULL **stub** for
`glVertexPointer`, so the stub was called and the pointer state stayed 0.
0256 prefers the linked GLES 1 function first and only then asks EGL. It also
re-applies the saved vertex array before every `glDrawArrays`/`glDrawElements`
and logs the first `[gl] glVertexPointer real ...` / `[gl] glDrawArrays(...)`.

## Build 0319

0256 proved the vertex pointer was real and non-NULL, but the crash was still a
NULL source in Mesa's `nvc0_update_user_vbufs_shared`. That path copies every
**enabled** client array, not just the vertex one: the engine enables the
color/normal arrays without ever setting their pointers (Adreno tolerated it).
0319 sets a zero array for vertex, texcoord, color and normal before every
engine draw, and disables color/normal for the scale quad.

## Build 0336

The 0319 log reached frame 358 (no crash) but showed
`GL_INVALID_ENUM in glNormalPointer(type = GL_LINE_STRIP)`: the normal-pointer
call used the four-argument vertex/texcoord signature, while
`glNormalPointer(type, stride, pointer)` takes three. Fixed; the 36 errors
should disappear. The A fallback tap is now held for three frames and uses
pointer 0, and the panel no longer releases synthetic slots.

## Build 202612062006

0336 reached frame 359 with no crash. The normal-pointer errors were fixed.
The A fallback now sends **one** touch (two simultaneous touches made the menu
handler drop it), held for 10 frames, low on the screen `(400,400)` where the
"TAP THE SCREEN" prompt is drawn; after frame 600 it goes back to the gameplay
context tap.

## Build 202612062014 (touch panel)

A works, the menu draws, but the physical panel does not. The port now logs
`[input] hid touch states=<n> count=<n>` once a second even when nothing is
touched, so the log says whether the HID LIFO is delivering samples. It also
zeroes `HidTouchScreenState` per poll, keeps the previous finger when there is
no new sample, and echoes one move after a down (engine menu buttons need
press -> move -> release; a still finger never wobbles).

If the states line stays `states=0 count=0` while a finger is on the panel, the
problem is below the port (HID/shared memory), not the engine touch path.

## Why the panel did nothing until 2014

`hidGetTouchScreenStates()` returns the **number of states it wrote**, not a
`Result`. The 0336 build tested it with `R_FAILED()`, which treats the normal
return value `1` as a failure and returned before reading the touch. That is
why A worked (it is synthetic) but the panel never did. 2014 uses `size_t` and
only returns when the count is 0.

If a crash remains, `crash.log` plus the last `[gl]`/`[io]` lines in
`debug.log` are the useful pair. The PC offset names the function with
`arm-none-eabi-addr2line -f -e bia2_nx.elf <offset>`.







