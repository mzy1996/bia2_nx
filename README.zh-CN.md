[English](README.md) | [简体中文](README.zh-CN.md)

# 战火兄弟连 2：全球前线 HD — Nintendo Switch（v1.0.0）

Gameloft《Brothers in Arms 2: Global Front HD》（Android **armeabi-v7a**，
1.0.4，包名 `com.gameloft.android.GAND.GloftBia2.bia2`）的 Nintendo Switch
非官方移植。运行的是游戏自带的 32 位原生引擎 `libbia2.so` —— 不是模拟器，
也没有 Java 虚拟机。

```
64 位启动器 NRO  ──安装──▶  32 位游戏程序（ExeFS 覆盖）
   （libnx）                  libnx32 + Mesa 20.1（nouveau）
```

引擎以 AArch32 进程跑在主机自身的 32 位执行环境里，下面垫 libnx32，图形走
Mesa 的 GLES 1.1 固定管线。引擎期望的 Java 层由移植层用 C 按名字应答
（`GLMediaPlayer` / `GLResLoader` / `BIA2`），音频由 48 kHz 立体声混音器
输出到 audout。

## 状态

| | |
|---|---|
| 32 位游戏程序（NSO + NPDM + NSP） | **构建通过**，`check_nso.py`、`check_npdm.py` 通过 |
| 64 位启动器 NRO（内嵌 NSP） | **构建通过**，图标取自 APK 的 `res/drawable/icon.png` |
| 导入符号 | 93 个（69 个 `gl*` 交给 GL 层），90 个已绑定，3 个弱符号按 NULL |
| 引擎入口 | 6 个 `Java_*` 全部找到：GetJNIEnv、GLResLoader/GLMediaPlayer/BIA2 nativeInit、GameRenderer nativeInit/nativeRender |
| JNI 应答 | BIA2 8 + GLMediaPlayer 31 + GLResLoader 5 个方法 |
| GLES 1.1 | `libGLESv1_CM.a` 整库链接，58 个引擎用到的入口保活；OES FBO 映射到 core |
| ATC 纹理 | 优先 ATC→DXT1/DXT3/DXT5，驱动没有 S3TC 时退回 RGBA |
| 音频 | 1351 个 `sound_%04d.ogg`，独立混音线程、线性重采样、3/4 余量；SoundPool/MediaPlayer/GLAsyncPlayer 三种通道 |
| 输入 | 双摇杆 + 按键合成触摸，坐标取自 Vita 版实测的 800×480 HUD 位置 |
| 片头动画 | `intro.mjpeg`（由 `intro.mp4` 转出，1376 帧/18 MB），任意键或触摸跳过 |
| **实机验证** | 已进教学关：片头、触摸、左摇杆移动、A 掩体、B 互动、ZR 开火、Y 换弹、右摇杆视角均工作；**白模已修复** |

实机日志在 `sdmc:/switch/bia2_nx/debug.log`，排查项见 `docs/PORT_STATUS.md`。
启动时先播放 `intro.mjpeg`，任意键/触摸可跳过；停在 TAP 画面时点屏幕或按 A。

## 需要什么

* 游戏本体 APK：**1.0.4**，`lib/armeabi-v7a/libbia2.so` 为 **6999263 字节**。
* 配套缓存：`gameloft/games/bia2/`（`obj`、`sprites`、`game_textures`、
  `sounds/`、`TEXT_*` 等）。1.0.4 的 UKR-RUS 缓存也可以：游戏内文本是
  `TEXT_EN/DE/FR/IT/SP/JP/CH`，没有 `TEXT_RU`；中文用 `TEXT_CH`。
* 已装 Atmosphère（支持 32 位 homebrew）的 Switch，以及能为 NRO 安装转发器的
  启动器（sphaira 或同类）。

仓库里没有任何游戏内容：没有 APK、没有数据、没有贴图。APK 与数据请自备。

## SD 卡目录

```
sdmc:/switch/bia2_nx/
├── bia2_nx.nro                 ← 启动器（先运行它安装 32 位程序）
├── Brothers In Arms 2.apk      ← 任意名字，必须含 libbia2.so
├── config.ini                  ← 首次运行后生成
└── gameloft/games/bia2/
    ├── obj  sprites  game_textures  fonts  gui  clev  l  ...
    ├── sounds/sound_0000.ogg ...
    └── TEXT_EN TEXT_DE TEXT_FR TEXT_IT TEXT_SP TEXT_JP TEXT_CH
```

`res/raw/` 会在第一次启动时从 APK 解到 `bia2_nx/res/raw/`，供
`GLResLoader.getSoundRaw` 使用。存档写在 `gameloft/games/bia2/BIA2.data`
等原位置。

## 片头动画

引擎本身没有视频解码器：Android 上 `intro.mp4` 由平台 `MediaPlayer` 播放。
移植层带了一个小播放器（`source/bia2_intro.c`），读取：

```
sdmc:/switch/bia2_nx/intro.mjpeg
```

生成方式（需要 PC 上的 ffmpeg）：

```sh
python tools/make_intro.py \
  gameloft/games/BIA2/intro.mp4 \
  gameloft/games/BIA2/intro.mjpeg \
  --quality 6
```

本机的 `intro.mp4` 是 480×270 / 23.98 fps / 57.4 秒，转换结果是
**1376 帧、约 18 MB**（含 AAC → 48 kHz 立体声 PCM）。把生成的
`intro.mjpeg` 直接放到 `sdmc:/switch/bia2_nx/` 即可（也兼容
`gameloft/games/bia2/` 或 `BIA2/`）。启动时播放，任意键或触摸跳过；没有这个
文件就跳过片头。

## 构建

需要 devkitPro（devkitA64 + devkitARM）和 MSYS2。`portlibs32/` 里是
Mesa 20.1 的 AArch32 构建。

```sh
./build.sh              # 32 位游戏程序 bia2_nx.nsp
./launcher/build.sh     # 64 位启动器 launcher/bia2_nx.nro
./package.sh            # 生成 dist/ 的 SD 包
```

`build.sh` 末尾会跑 `check_nso.py` / `check_npdm.py`。`tools/imports.cfg`
与 `source/imports.c` 是从 `libbia2.so` 生成的；换引擎版本后重新生成：

```sh
python runtime/tools/gen_imports.py --libs <含 libbia2.so 的目录>
python tools/gen_gl_keep.py <libbia2.so> source/bia2_gl_keep.c
```

## 按键

触摸坐标是 800×480 设计空间（引擎把 800×480 的画面放大到窗口）。

| Switch | 动作 | 合成触摸 |
|---|---|---|
| 左摇杆 / 十字键上下 | 移动（HUD 隐藏时禁用） | HUD 摇杆 (121,354)，半径 50；先按中心再拖 |
| 右摇杆 / 触摸屏滑动 | 视角 | 从 (520,240) 连续拖动 |
| ZR | 开火（按住） | Fire (650,407) |
| R | 手雷 | grenade (744,92) |
| ZL | 机瞄 | iron sight (782,469) |
| A | 短按躲掩体 / 无掩体时长按冲刺 | cover/sprint (742,296)，按住 12 帧 |
| B | 互动（图 1 的手形按钮） | interact (398,300) |
| X | 站/蹲/卧 | stance (17,456) |
| Y | 武器栏单击 → 换弹 | weapon (665,47) |
| 十字键左/右 | 武器栏左/右滑 → 换武器 | 从 (665,47) 拖到 (560/770,47) |
| + | 暂停 | pause (43,39) |
| 触摸屏 | 菜单、屏幕按钮 | 直接透传并按窗口缩放 |

这些坐标来自 PS Vita 版的实测；在 Switch 上第一次运行时如果某个键点不到，
改 `source/bia2_input.c` 顶部的宏即可。

## 与 Vita 版的关系

* PS Vita 移植（MetalSyntax / brothers-in-arms-2-vita）提供了 1.0.4 的启动
  顺序、JNI 方法表、HUD 坐标和 ATC→DXT 转码；本移植把这些接到 Switch 的
  `android32` 运行时上。
* 图形参考 `nova_nx`：同样是 GLES 1.1 的 Gameloft 引擎，OES FBO / 固定管线
  的处理方式一致。

## 已知风险

* **未上实机**。最可能出问题的地方是 Mesa ES1 上下文、OES FBO 映射和
  `glCopyTexSubImage2D` 的缩放 pass；`debug.log` 会逐项打印。
* 引擎的 `SCREEN_WIDTH/SCREEN_HEIGHT` 在 `.rodata`，移植层在
  `so_map_writable()` 期间改成 800×480；如果某个版本不导出这两个符号，日志
  会写 `MISSING`。
* `intro.mp4` 不播放（`loadMovie` 直接返回）；引擎不等待它。
* 中文是否能显示取决于 `fonts` 里是否有 CJK 字形；`TEXT_CH` 文件本身存在。

《Brothers in Arms 2: Global Front》及其全部素材版权归 Gameloft /
Gearbox Software 所有。本仓库不包含其中任何部分；移植层自身代码为 MIT。











