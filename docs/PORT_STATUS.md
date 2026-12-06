# BIA2 NX — port status and first-run checklist

## What is proven here

A 32-bit-capable Eden build boots the NSP to the game's
"TAP THE SCREEN TO CONTINUE" screen: GLES 1.1 context (Mesa nouveau),
ATC textures, the 800x480 -> window scale pass and the audio mixer all run.
That is an emulator result, not hardware. What is checked:

* `./build.sh`: ELF32 link, NSO conversion, NSP packing, `check_nso.py` and
  `check_npdm.py` pass.
* `./launcher/build.sh`: 64-bit NRO with the NSP in romfs.
* `tools/imports.cfg` / `source/imports.c`: 93 imports, 90 bound, 3 weak null,
  0 missing; 69 `gl*` are left to the GL layer.
* `source/bia2_gl_keep.c`: the 58 GLES1 entry points the engine imports are
  kept in the image (the whole `libGLESv1_CM.a` is linked).
* Eden run: `[egl] config: ES1 ...`, `[scale] engine 800x480 ... -> window`,
  `[audio] mixer up (main thread)` and the loading screen shown correctly.
* The six `Java_*` entry points and `SCREEN_WIDTH`/`SCREEN_HEIGHT` exist in
  `libbia2.so` (readelf/nm).

## First run: read debug.log in this order

`debug.log` is in `sdmc:/switch/bia2_nx/`. The lines are written in boot order.

1. `[boot]` / `[setup]` — APK found, `libbia2.so` unpacked, `res/raw/`
   extracted. If this fails, the APK name/content is wrong.
2. `[bia2] ... mapped at ...` and `SCREEN_WIDTH patched` — the engine image
   loaded and its design size was written before `so_finalize`.
3. `[bia2] data: gameloft/games/bia2` — the cache was found. If this line is
   missing, the fatal screen says which file is absent.
4. `[egl] config: ES1 ...` and `[egl] GLES 1 context` — this is the single most
   important line. `FALLBACK, the engine needs ES 1.1` means Mesa offered no
   ES1 config; the engine will draw nothing.
5. `[egl] ... glMatrixMode <non-NULL>, glGenFramebuffersOES <non-NULL>` — the
   fixed pipeline and the OES FBO wrappers.
6. `[gl] extensions: ...` — must contain `GL_AMD_compressed_ATC_texture`; the
   first ATC upload logs `-> DXT1/DXT3/DXT5` or `-> RGBA (no S3TC)`.
7. `[bia2] GLResLoader.nativeInit done`, `GLMediaPlayer.nativeInit done`,
   `BIA2.nativeInit done` — JNI tables answered. A missing method shows as
   `[jni] unhandled ...` and later a `NULL` return.
8. `[bia2] GameRenderer.nativeInit done` — `appInit()` returned. If
   `ApplicationImpl::Init() failed` is shown, the data layout is wrong (the
   engine sets `mbAppRequestExit`).
9. `[bia2] entering the render loop` and `[bia2] frame N presented`.
10. `[atc] first texture ...` and `[audio] loadSound(...)` — assets are being
    read. If the picture is black but these appear, the problem is after the
    upload (DXT/format or the scale pass).

## Touch

The port reads the real touch panel with `hidGetTouchScreenStates` and maps its
1280x720 coordinates to the engine's 800x480 space. In Eden the mouse did not
produce panel touches in our runs, so that path is verified on hardware only.
As a fallback, **A** sends a tap at the screen centre (and the context-action
tap), which is enough to pass the "TAP THE SCREEN TO CONTINUE" screen.

## Likely failure points

* **ES1 context.** Mesa 20's nouveau on Switch should advertise
  `EGL_OPENGL_ES_BIT` (nova_nx relies on it). If not, the log says `FALLBACK`;
  there is no ES2 path in this engine.
* **OES FBO.** The wrappers map `*OES` to Mesa's core names. If Mesa's ES1
  dispatch lacks the core names, `[gl] OES FBO -> core: gen 0 ...` appears and
  the engine's render targets fail. The fallback probes the OES names too.
* **Scale pass.** The pass copies the engine's 800×480 viewport into a texture
  and draws it over the window. If the picture is in a corner, the viewport
  detection (`GL_VIEWPORT`) did not match; if it is black, the copy came from
  the wrong FBO (`GL_FRAMEBUFFER_BINDING`).
* **Texture memory.** Without S3TC every ATC block becomes RGBA (4–8× the
  bytes). If the game runs out of memory, the log stops around
  `[atc] first texture ... -> RGBA (no S3TC)`.
* **Input coordinates.** The Vita port's HUD points are for 800×480. If a
  button misses, the touch is still delivered; log `[input]` lines (or add
  temporary ones) and adjust the macros in `source/bia2_input.c`.

## Known gaps

* No intro video (`GLMediaPlayer.loadMovie` logs and returns).
* No online / GLLive / IAP; `IsWifiEnabled` is 0, `OpenGLive` and
  `launchIGP` are ignored.
* Chinese text: `TEXT_CH` exists; whether the `fonts` archive has CJK glyphs
  is not verified.
* The launcher only checks `obj` and `sounds/sound_0000.ogg`; a cache with
  those two but missing a texture pack still fails later in the engine.



## White characters (fixed on hardware)

The scale pass left `glColor4f(1,1,1,1)` and unit 0's texture env/binding
behind. The engine's next frame uses the current color for untextured
geometry, so the opening cutscene's soldiers drew pure white. 2030 saves and
restores the current color, unit 0 texture binding, texture env mode, active
unit and client unit. ATC RGBA fallbacks now also call `glGenerateMipmap`,
because a mipmap min-filter with only level 0 makes the texture incomplete.

Hardware confirmed the fix after build 2040, which also tracks
`glClientActiveTexture` per unit; the engine uses multitexture for the 3D
world, and a single saved `glTexCoordPointer` was corrupting unit 1.


