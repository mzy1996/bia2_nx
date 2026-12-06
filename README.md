[English](README.md) | [简体中文](README.zh-CN.md)

# Brothers in Arms 2: Global Front HD — Nintendo Switch (v1.0.0)

An unofficial port of Gameloft's *Brothers in Arms 2: Global Front HD*
(Android **armeabi-v7a**, 1.0.4, package
`com.gameloft.android.GAND.GloftBia2.bia2`) to the Nintendo Switch. It runs
the game's own 32-bit engine, `libbia2.so` — no emulator, no Java VM.

```
64-bit launcher NRO  ──installs──▶  32-bit game program (ExeFS override)
      (libnx)                          libnx32 + Mesa 20.1 (nouveau)
```

The engine runs as an AArch32 process on the console's own 32-bit execution
support, with libnx32 underneath and Mesa's GLES 1.1 fixed-function pipeline.
The Java layer the engine expects is answered in C (`GLMediaPlayer`,
`GLResLoader`, `BIA2`); audio is a 48 kHz stereo mixer on audout.

## Status

| | |
|---|---|
| 32-bit game program (NSO + NPDM + NSP) | **builds**; `check_nso.py` / `check_npdm.py` pass |
| 64-bit launcher NRO (NSP in romfs) | **builds**; icon from the APK's `res/drawable/icon.png` |
| Import binding | 93 imports (69 `gl*` through the GL layer), 90 bound, 3 weak → NULL |
| Engine entry points | all six `Java_*` found |
| JNI answers | BIA2 8 + GLMediaPlayer 31 + GLResLoader 5 |
| GLES 1.1 | the whole `libGLESv1_CM.a` linked, the 58 entry points the engine uses kept live |
| ATC textures | ATC → DXT1/DXT3/DXT5 when S3TC exists, RGBA otherwise |
| Audio | all 1351 `sound_%04d.ogg`; dedicated mixer thread, linear resampling and 3/4 headroom; SoundPool / MediaPlayer / GLAsyncPlayer |
| Input | both sticks and buttons as synthetic touches at the Vita port's measured HUD points |
| Intro | `intro.mjpeg` (built from `intro.mp4`, 1376 frames/18 MB); any button or touch skips |
| **Hardware** | Reaches the tutorial: intro, touch, left-stick movement, A cover, B interact, ZR fire, Y reload and right-stick look work; **white models fixed** |

The hardware log is `sdmc:/switch/bia2_nx/debug.log`; see `docs/PORT_STATUS.md`.
The intro plays first and any button/touch skips it; at the TAP screen tap or press A.

## What you need

* The 1.0.4 APK, whose `lib/armeabi-v7a/libbia2.so` is **6999263 bytes**.
* Its cache `gameloft/games/bia2/` (`obj`, `sprites`, `game_textures`,
  `sounds/`, `TEXT_*`, ...). The UKR-RUS cache works: the game's text files are
  `TEXT_EN/DE/FR/IT/SP/JP/CH`; there is no `TEXT_RU`, and Chinese is `TEXT_CH`.
* A Switch with Atmosphère (32-bit homebrew support) and a launcher that can
  install a forwarder for an NRO (sphaira or equivalent).

Nothing of the game is in this repository.

## SD layout

```
sdmc:/switch/bia2_nx/
├── bia2_nx.nro                 the launcher; run it once to install
├── Brothers In Arms 2.apk      any name, must contain libbia2.so
├── config.ini                  written on the first run
└── gameloft/games/bia2/
    ├── obj  sprites  game_textures  fonts  gui  clev  l  ...
    ├── sounds/sound_0000.ogg ...
    └── TEXT_EN TEXT_DE TEXT_FR TEXT_IT TEXT_SP TEXT_JP TEXT_CH
```

`res/raw/` is extracted from the APK into `bia2_nx/res/raw/` at the first
start (for `GLResLoader.getSoundRaw`). Saves stay next to the data
(`BIA2.data` etc.).

## Intro video

The engine has no video decoder (Android's `MediaPlayer` played `intro.mp4`).
The port carries a small player (`source/bia2_intro.c`) that reads:

```
sdmc:/switch/bia2_nx/intro.mjpeg
```

Build it on the PC with ffmpeg:

```sh
python tools/make_intro.py \
  gameloft/games/BIA2/intro.mp4 \
  gameloft/games/BIA2/intro.mjpeg \
  --quality 6
```

The 1.0.4 `intro.mp4` is 480x270 / 23.98 fps / 57.4 s; the result is
**1376 frames, ~18 MB** with the AAC track converted to 48 kHz stereo PCM.
Copy `intro.mjpeg` to `sdmc:/switch/bia2_nx/` (the cache folders work too).
Any button or touch skips it; without the file the intro is skipped.

## Building

devkitPro (devkitA64 + devkitARM) and MSYS2; `portlibs32/` holds Mesa 20.1 for
AArch32.

```sh
./build.sh              # 32-bit program: bia2_nx.nsp
./launcher/build.sh     # 64-bit launcher: launcher/bia2_nx.nro
./package.sh            # dist/ SD package
```

`build.sh` ends with `check_nso.py` and `check_npdm.py`. After changing the
engine build, regenerate the import and GL tables:

```sh
python runtime/tools/gen_imports.py --libs <dir with libbia2.so>
python tools/gen_gl_keep.py <libbia2.so> source/bia2_gl_keep.c
```

## Controls

Touch coordinates are in the engine's 800×480 design space (the port scales the
picture to the window).

| Switch | Action | Synthetic touch |
|---|---|---|
| Left stick / D-pad up-down | move (disabled while the HUD is hidden) | HUD stick (121,354), radius 50; centre press first |
| Right stick / touch-panel drag | look | continuous drag from (520,240) |
| ZR | fire (hold) | Fire (650,407) |
| R | grenade | (744,92) |
| ZL | iron sight | (782,469) |
| A | tap cover / hold sprint when no cover | (742,296), held 12 frames |
| B | interact (the hand button) | (398,300) |
| X | stance | (17,456) |
| Y | weapon-bar tap -> reload | (665,47) |
| D-pad left/right | weapon-bar swipe -> switch | drag (665,47) to (560/770,47) |
| + | pause | (43,39) |
| Touch panel | menus, on-screen buttons | passed through, scaled |

The points are the PS Vita port's measured ones; edit the macros at the top of
`source/bia2_input.c` if a button misses on hardware.

## Credits

* [brothers-in-arms-2-vita](https://github.com/metalsyntax/brothers-in-arms-2-vita)
  — the 1.0.4 boot sequence, JNI table, HUD coordinates and ATC→DXT transcode.
* nova_nx and MC2BP_NX — the android32 runtime and the
  GLES 1.1 / OES handling.
* Mesa (nouveau), libnx, devkitPro, stb_vorbis.

The game and all its assets belong to Gameloft / Gearbox Software. This
repository contains none of them; the port's own code is MIT.











