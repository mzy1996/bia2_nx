# bia2_nx v1.0.0

Nintendo Switch 移植版 **战火兄弟连 2：全球前线 HD**（Android 1.0.4 / armeabi-v7a）。

## 本版内容

- 压缩包内只有 `bia2_nx.nro` 启动器，不包含 NSP；运行 NRO 会安装内嵌的 32 位程序

- 32 位引擎运行在 libnx32 + Mesa 20.1（nouveau）上
- GLES 1.1 固定管线、ATC→RGBA 纹理回退、800×480→窗口缩放
- 片头动画 `intro.mjpeg`（由游戏自带 `intro.mp4` 转换）
- 触摸屏、左摇杆移动、右摇杆视角、A/B/X/Y/ZL/ZR/R、十字键换武器
- 音频：独立混音线程、线性重采样、3/4 混音余量，减少爆音
- A：短按掩体；无掩体时长按冲刺
- HUD 隐藏时禁用左摇杆合成触摸

## 使用方法

1. 解压到 SD 卡根目录，保持 `switch/bia2_nx/` 结构。
2. 自备 Android 1.0.4 APK（含 `lib/armeabi-v7a/libbia2.so`，6999263 字节）。
3. 自备游戏缓存 `gameloft/games/bia2/`（`obj`、`sprites`、`sounds` 等）。
4. 从 HOME 菜单运行 `bia2_nx`。

## 说明

- 压缩包**不包含**游戏 APK、缓存数据或任何游戏资源之外的官方文件。
- `intro.mjpeg` 是从玩家自备的 `intro.mp4` 转换出的派生文件，仅随本发布提供。
- 本项目与 Gameloft / Nintendo 无关。

完整构建与按键说明见仓库中的 `README.zh-CN.md`。

