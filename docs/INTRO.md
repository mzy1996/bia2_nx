# Intro video

`source/bia2_intro.c` is adapted from nova_nx's `nova_intro.c`. It runs after
the GL context is up and before `GameRenderer.nativeInit()`, draws one
fixed-function textured quad per frame, and plays the audio track through
`rt_audout` (the same 48 kHz stereo output the game uses).

## File

The engine has no decoder, so the port reads a simple MJPEG container:

```
MJPG | version | count | width | height | fps_num | fps_den |
audio_offset | audio_bytes | count x (offset, size) | frames | s16le stereo 48k
```

Build it from the player's own `intro.mp4`:

```sh
python tools/make_intro.py \
  gameloft/games/BIA2/intro.mp4 \
  gameloft/games/BIA2/intro.mjpeg \
  --quality 6
```

The 1.0.4 video is 480x270, 23.98 fps, 57.4 s; the output here is 1376
frames / 18 MB, with the AAC track converted to 48 kHz stereo PCM.

Copy `intro.mjpeg` to one of:

```
sdmc:/switch/bia2_nx/intro.mjpeg
sdmc:/switch/bia2_nx/gameloft/games/bia2/intro.mjpeg
sdmc:/switch/bia2_nx/gameloft/games/BIA2/intro.mjpeg
```

Any button or panel touch skips it. If `intro.mjpeg` is absent, the intro is
skipped and the game starts directly.

## GL state

The player runs with `bia2_gl_scale_begin()` set, so the scale pass's
client-array reapply does not overwrite the video's quad. On exit it restores
the texture environment, texture binding, client arrays and the scale-pass
saved state before the engine's first call.
