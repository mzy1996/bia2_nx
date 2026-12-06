# bia2_nx v1.0.0 — Brothers in Arms 2: Global Front HD

[English](#english) | [简体中文](#简体中文)

## English

An unofficial Nintendo Switch port of Gameloft's **Brothers in Arms 2: Global
Front HD** (Android 1.0.4, armeabi-v7a). The game's own 32-bit `libbia2.so`
runs on libnx32 with Mesa 20.1 (nouveau); no emulator and no Java VM.

### In this release

- GLES 1.1 fixed-function rendering, ATC→RGBA texture fallback and
  800×480→window scaling
- Intro movie `intro.mjpeg`, converted from the game's own `intro.mp4`
- Touch screen, left-stick movement, right-stick camera, A/B/X/Y, ZL/ZR/R and
  D-pad weapon switching
- Audio: dedicated mixer thread, linear resampling and 3/4 mix headroom to
  avoid crackle
- A: tap to take cover; hold to sprint when the HUD button is the sprint icon
- Left stick is disabled while the HUD is hidden

### Install

1. Extract the archive to the SD card, keeping `switch/bia2_nx/`.
2. Supply your own Android 1.0.4 APK containing
   `lib/armeabi-v7a/libbia2.so` (6999263 bytes).
3. Supply the game cache at `gameloft/games/bia2/` (`obj`, `sprites`, `sounds`,
   ...).
4. Launch `bia2_nx` from the HOME menu. The NRO installs the embedded 32-bit
   program; no separate NSP is needed.

### Notes

- The archive contains **only** `bia2_nx.nro`, `intro.mjpeg`, README/docs and
  the license. It does **not** contain the APK, game cache or other game data.
- `intro.mjpeg` is a derived file made from the player's own `intro.mp4`.
- Not affiliated with Gameloft or Nintendo.

See `README.md` in the repository for the full build and controls.

## 简体中文

Gameloft《战火兄弟连 2：全球前线 HD》（Android 1.0.4，armeabi-v7a）的
Nintendo Switch 非官方移植。游戏自带的 32 位 `libbia2.so` 运行在
libnx32 + Mesa 20.1（nouveau）上，不是模拟器，也没有 Java 虚拟机。

### 本版内容

- GLES 1.1 固定管线、ATC→RGBA 纹理回退、800×480→窗口缩放
- 片头动画 `intro.mjpeg`，由游戏自带的 `intro.mp4` 转换
- 触摸屏、左摇杆移动、右摇杆视角、A/B/X/Y、ZL/ZR/R、十字键换武器
- 音频：独立混音线程、线性重采样、3/4 混音余量，减少爆音
- A：短按躲掩体；无掩体、HUD 按钮变为冲刺图标时长按冲刺
- HUD 隐藏时禁用左摇杆合成触摸

### 安装

1. 解压到 SD 卡根目录，保持 `switch/bia2_nx/` 结构。
2. 自备 Android 1.0.4 APK（含 `lib/armeabi-v7a/libbia2.so`，6999263 字节）。
3. 自备游戏缓存 `gameloft/games/bia2/`（`obj`、`sprites`、`sounds` 等）。
4. 从 HOME 菜单运行 `bia2_nx`。NRO 会安装内嵌的 32 位程序，不需要单独的 NSP。

### 说明

- 压缩包**只包含** `bia2_nx.nro`、`intro.mjpeg`、README/docs 和许可证；
  **不包含** APK、游戏缓存或其他游戏数据。
- `intro.mjpeg` 是从玩家自备的 `intro.mp4` 转换出的派生文件。
- 本项目与 Gameloft / Nintendo 无关。

完整构建与按键说明见仓库中的 `README.zh-CN.md`。
