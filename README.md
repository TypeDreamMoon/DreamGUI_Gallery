# DreamGUI Gallery

面向 Unreal Engine 5.8 的可交互 UI 展厅。默认地图里有九个展项。首页按 **9** 进入武器改装工坊，按 **8** 进入跑车展厅，按 **7** 环绕灯塔海湾，或按 **1** 运行万按钮基准。

[九个展项与源码导览](Docs/Exhibits.md) · [English quick start](Docs/Exhibits.md#english-quick-start) · [性能数据](Docs/Performance.md) · [运行测试](#重复测试)

[![暮星 · 选择零件和涂装](Docs/Exhibits/Workshop.png)](Docs/Workshop.md)

[武器改装工坊](Docs/Workshop.md) · [拆展开关](Docs/Exhibits/WorkshopExploded.png) · [3D Designer](Docs/Exhibits/SpatialDesigner.png) · [Profiler](Docs/Exhibits/Profiler.png) · [双手柄预览](Docs/Exhibits/WorkshopXR.png) · [跑车色轮](Docs/Exhibits/LabWheel.png)

[前盖向后扩散](Docs/Exhibits/LabFrontWave.png) · [车尾向前扩散](Docs/Exhibits/LabRearWave.png) · [拆展与参数标注](Docs/Exhibits/LabExploded.png) · [精调展台](Docs/Exhibits/Studio.png)

[亮面离子蓝](Docs/Exhibits/StudioBlue.png) · [同色哑光](Docs/Exhibits/StudioSatin.png) · [车门打开](Docs/Exhibits/StudioDoors.png) · [灯塔海湾](Docs/Exhibits/Harbor.png) · [展厅全景](Docs/Exhibits/Gallery09.png)

## 快速体验

Windows 包请完整解压，保留 `Engine` 和 `DreamGUI_Gallery` 两个目录，在根目录运行 `DreamGUI_Gallery.exe`。源码运行方式见下节。

- **首页**　点卡片、按数字 1 到 9，或用方向键选择后按 Enter。右上角可切换中英文、查看操作说明或随机体验。
- **武器改装工坊**　按 9，点击模型换装或长按浮动标签。按 B 对比方案，E 拆展，F 录制性能，P 拍照。另有 [3D Designer 练习关卡和帧记录回放](Docs/Workshop.md)。
- **交互实验室**　按 8 后点车身展开色轮，选色观察扩散，点中心取消。点车轮换轮毂，拖动环绕，按 E 拆解并点选零件，T 开关标注。用 `-GalleryExhibit=lab` 直达。
- **精调展台**　按 Tab 切到配色面板，也能用 `-GalleryExhibit=studio` 直达。拖动色带自选颜色。两个模式均可用 M 换漆面，L 切车灯，O 开车门，P 保存照片。
- **展项内**　按 G 返回首页，Page Up / Page Down 切换展项。新展项里可以用 R 重置当前页，用 D 查看组件。操作状态在本次运行中保留。编辑标题时快捷键让给输入框。
- **基准测试**　打开第一项，点按钮看波纹，按 2 进入世界空间，T 倾斜画布，I 切换渲染路径，B 开始或取消对比。点击左上角标志或按 G 返回。命令行基准、旧交互巡检和头显启动仍直接进入原场景。

| 展项 | 试试看 | 示例实现 |
| --- | --- | --- |
| 01 · 万按钮矩阵 | 在三种布局和渲染路径之间切换 | [构建按钮树](Source/DreamGUI_Gallery/GalleryButtonWall.cpp) |
| 02 · 飞行控制台 | 拉动油门和高度，切换星轨，点火加速 | [原生滑杆、开关与进度条](Source/DreamGUI_Gallery/GalleryFlight.cpp) |
| 03 · 动画曲线 | 对比四种缓动，拖动曲线或时间轴 | [曲线与交互](Source/DreamGUI_Gallery/GalleryMotionLab.cpp) |
| 04 · 世界信标 | 选择正在转动的世界面板上的信标，给它充能 | [2,048 个光点和五条能量条](Source/DreamGUI_Gallery/GallerySignals.cpp) |
| 05 · 海报排版 | 输入标题，设置样式，把画板单独导出 PNG | [原生文本输入与视口区域截图](Source/DreamGUI_Gallery/GalleryTypeLab.cpp) |
| 06 · 拖放背包 | 拖到装备栏、分两次点按交换、一键装备 | [指针拖放和槽位状态](Source/DreamGUI_Gallery/GalleryCargo.cpp) |
| 07 · 灯塔海湾 | 环绕海岛、切换昼夜、让船启航 | [随物体移动的三张世界画布](Source/DreamGUI_Gallery/GalleryHarbor.cpp) |
| 08 · 跑车定制展厅 | 拾取表面、车漆扩散、零件拆展、精调和拍照 | [交互色轮](Source/DreamGUI_Gallery/GalleryInspectionRing.cpp) · [展台](Source/DreamGUI_Gallery/GalleryStudio.cpp) |
| 09 · 暮星工坊 | 更换配件、拆展、保存对比方案，回放采集记录 | [空间标注](Source/DreamGUI_Gallery/GalleryWorkshopSpatial.cpp) · [本地回放](Tools/Profile.html) |

[六阶段实测](Docs/Performance.md) · [Quest 3](Docs/Performance.md#quest-3-分区版实机结果) · [小米 14 Pro](Docs/Performance.md#小米-14-pro-实机) · [原始基线](Docs/Baseline.md) · [阶段报告](Tools/Stages/README.md) · [手机与 Quest](Tools/Mobile/README.md)

## 从源码运行

1. 准备 Unreal Engine 5.8 和 Visual Studio 的 C++ 游戏开发工具。本机验证使用 UE 5.8.4 和 Visual Studio 2022。
2. 在项目根目录用 PowerShell 7.2 或更新版执行下方命令来初始化子模块并构建。将引擎目录替换为本机路径。
3. 打开 `DreamGUI_Gallery.uproject` 并点击 **Play**。默认地图是 `/Game/Gallery/Maps/L_01_10000Buttons`。关卡保存一个可编辑的 Gallery Button Wall 场景对象。默认进入展厅，选择万按钮矩阵时才创建 10,000 个按钮。

```powershell
git submodule update --init Plugins/DreamGUI
pwsh -NoProfile -File .\Tools\BuildGallery.ps1 -Engine 'D:\UE_5.8'
```

在已装好子模块的本地工作区可以直接构建。给构建命令加 `-Package` 会生成 Win64 Development 游戏，位置在 `Artifacts/Build-*/Windows/`。使用该目录下的 `DreamGUI_Gallery.exe`，分发时保留整个 Windows 目录。

### 依赖和发布

插件来自 [DreamGUI](https://github.com/TypeDreamMoon/DreamGUI)。当前子模块固定在 [6022b0fbe](https://github.com/TypeDreamMoon/DreamGUI/tree/6022b0fbebe0b5a08062054bfc9aa5c6d5349413)。首次获取工程可执行 `git clone --recurse-submodules https://github.com/TypeDreamMoon/DreamGUI_Gallery.git`。该版本包含矩形实例化、动画时钟、表面拾取、交互区域、3D Designer 和 Profiler。

## 第一张地图

点击首页的“万按钮矩阵”进入。支持硬件矩形动画的设备在交互模式下默认选择 GPU。自动测量保持 Mesh 默认值，可传入 `-Renderer Gpu`。

![10,000 个可交互按钮在共享时钟下播放波浪](Docs/GPU-Screen.png)

| 操作 | 效果 |
| --- | --- |
| `1` Screen | 屏幕空间，矩阵挂在玩家屏幕画布下 |
| `2` World | 世界空间，共用一个 WorldSpace_DreamUI 根画布 |
| `3` Split | 世界空间，10,000 个独立根画布，共用一个场景锚点。此项内存需求高，见下方说明 |
| `W` / `S` / `C` | 波浪、旋转、纯颜色动画 |
| Still / 空格 | 静止画面或暂停、继续当前动画 |
| 点击矩阵 | 独立按钮回调，触发以该按钮为圆心的扩散波 |
| `T` | 倾斜世界画布，再按恢复正面。自动测试始终使用正面视角 |
| `U` | 在逐次上传与按帧合并 RectBlock 数据纹理写入之间切换 |
| `I` | 普通网格 Mesh → 硬件实例 Instanced → 共享动画时钟 GPU。切换时复用当前按钮树 |
| `H` | 显示或隐藏右侧仪表和页眉 |
| `B` | 启动对比或取消。默认比较 Screen 与 World，从 Split 启动时包含三种模式 |
| `R` | 在对比完成后显示或收起结果表。点击表格也能关闭，切换场景或动画后可查磁盘上的报告 |

每格都是一个运行时 `UDreamWidget`，有独立的 `UDreamRectBlock` 外观、`UUIButton` 按钮行为和悬停、按压、点击回调。按钮总数是 125 × 80。右侧控件使用独立的事件组件。三个布局都使用相同的矩阵坐标和颜色函数。

**独立画布**　Split 是极限测试。未裁剪的画布共享世界的空裁剪纹理。普通网格依旧为 10,000 张画布分别绘制，实例模式可以合并绘制状态兼容、顺序相邻的矩形。场景锚点和每个按钮的点击行为保持独立于合批决策。内存紧张的设备建议先用 `-Space Both`。

![世界空间透视与仪表](Docs/GPU-World.png)

## 选择渲染路径

| 路径 | 每帧如何更新 | 建议用途 |
| --- | --- | --- |
| Mesh | CPU 更新各控件，按需修改已有网格区段 | 传统控件、特殊材质和移动端对照 |
| Instanced | CPU 驱动按钮，提交可合并的矩形实例 | 需要跨画布合并的独立世界面板 |
| Gpu | CPU 提交共享时钟、调色板和交互覆盖色，顶点着色器计算各按钮的旋转、缩放和颜色 | 共享动画公式的同类矩形 |

硬件路径支持 SM5 及更高特性级别，也支持 Android 设备上的 Vulkan ES 3.1。桌面 ES 3.1 预览和 Android OpenGL ES 使用普通网格。显式请求实例化或 GPU 动画的自动基准会检查实际绘制数量，回退后不能当作硬件测量通过。普通交互时可回退到 CPU。GPU 模式下的几何顶点数按逻辑矩形计，每个按钮仍有完整输入行为。射线检测按相同时钟求出当前姿态。脚本 JSON 中的 `gpuAnimated` 为实际 GPU 动画绘制的每帧实例数。

## 重复测试

关闭同一项目的其他游戏和编辑器进程，尽量避免同时编译或运行其他 GPU 负载。下例在打包版上进行两轮比较。将 `-Executable` 换成 `-Engine 'D:\UE_5.8'` 可以用编译好的编辑器二进制运行 `-game`。

```powershell
pwsh -NoProfile -File .\Tools\RunBenchmark.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -Space All -Rows Batched -Renderer Gpu -Width 1920 -Height 1080 -Warmup 40 -Frames 120 -Rounds 2 -NoHUD
```

- `-Renderer Mesh|Instanced|Gpu` 指定路径。对比时保持原脚本其他参数一致，三条路径分别运行。检查结果文件的 `renderer` 字段。
- `-NoCanvasRayIndex` 仅在该次独立进程关闭画布内的空间索引。世界根画布索引仍保留。
- `-Space Screen|World|Both|Split|All` 选择布局。`Both` 只比较两种单画布路径。
- `-Rows Immediate|Batched|Both` 选择矩形样式上传路径，每条路径独立启动进程。两条路径都已优化纯顶点调色。复现优化前的原始插件行为需要历史版本。
- `-Shots` 在各项预热前截图。`-Trace` 写 Unreal Insights 跟踪，包含 `Gallery.<空间>.<动画>[.Input].R<轮数>` 区间。`-NoLayers` 仅禁用按钮自己的自动 Render Layer 晋升。
- 同时使用 `-Shots -NoHUD -Rows Both` 时，脚本会按测试项核对两次截图的 SHA-256，写出 `captures.csv`。任一对应 PNG 不同就会报错，便于检查截图。原图目录记录在 `runs.json` 的 `original` 字段里。
- 用 `-DryRun` 打印命令。只测屏幕空间、合并上传时可用 `-Space Screen -Rows Batched -Warmup 10 -Frames 30` 快速验证。

脚本复核实际点击、采样帧数、画布数量、分位数、帧率与绘制几何。通过后打开项目 `Saved/Comparisons/<批次>/index.html` 查看交互报告，或查看 `comparison.md`。每个子目录提供 `frames.csv`、`summary.csv`、`report.json` 和日志。游戏内按 B 产生的独立记录在游戏自身 `Saved/Benchmarks/<时间戳>/` 下。

HTML 可切换负载、上传方式、画布以及 60 / 90 / 120 Hz 帧预算。展开「查看各轮波动与构建开销」可以看到逐轮 FPS、P95 和按钮树构建时间。每个预算百分比代表实测帧中不超过对应时间上限的比例，显示器无需使用对应刷新率。

第二轮反向遍历空间，前一轮结尾和后一轮开头的相同布局会复用画布，同时重新做点击和绘制校验。构建时间沿用上一次创建按钮树的读数。切出 Split 时，独立游戏在帧末请求一次垃圾回收。Windows 上的 `processMiB` 和 `peakProcessMiB` 记录采样结束时的进程工作集和启动以来的工作集峰值，包含引擎本身。

### 首帧文字检查

[CheckFirstFrameText.ps1](Tools/CheckFirstFrameText.ps1) 每次启动一个新的 Gallery 进程，直接打开首页或武器改装工坊。在 1280 × 720 下取第 1、8、30 帧，与第 180 帧的静态文字区域比对。空间标注允许随模型小幅上下移动。检查过程中不会等待字形后台任务完成。

```powershell
& .\Tools\CheckFirstFrameText.ps1 -Executable $game -Scene home -Language zh
& .\Tools\CheckFirstFrameText.ps1 -Executable $game -Scene workshop -Language en
& .\Tools\CheckFirstFrameText.ps1 -Engine $engine -Scene workshop -Language zh -MobilePreview
```

将 `$game` 指向 Windows 包根目录的 `DreamGUI_Gallery.exe`，`$engine` 指向已构建 Gallery 编辑器目标的 UE 5.8 安装目录。结果在 `Saved/TextChecks/`。每轮保留四张游戏截图、运行日志和分区数据。

默认开启的 [Immediate Glyph Preview](https://github.com/TypeDreamMoon/DreamGUI/blob/6022b0fbebe0b5a08062054bfc9aa5c6d5349413/Docs/concepts/text.md#fonts) 会在首次绘制时填入可见字形，后台完成后原位提升轮廓精度。主动制作的逐字动画仍然可用。若项目更看重超长生僻字页面的首次生成成本，可在 DreamUI 的 Text 设置中关闭该选项。

### 回放与交互检查

```powershell
pwsh -NoProfile -File .\Tools\CheckGallery.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -Renderer Gpu -Movie
```

这个脚本从屏幕空间出发，依次点按按钮、切换动画、暂停和恢复、倾斜世界画布、切换上传方式、运行短对比、关闭结果、切换 Split 并检查快捷键。它使用游戏的输入路径，不移动桌面鼠标。截图和运行日志放在项目 `Saved/Tours/<批次>/`。加 `-Movie` 需要 PATH 里有 FFmpeg，可额外录制 240 帧、8 秒的无声视频。原始 PNG 序列在游戏目录的 `Saved/GalleryTour` 中。

以下截图演示游戏内的短对比表。窗口使用 30 个采样帧，HUD 开启。录制视频时，右侧读数固定为各段录制前 64 帧的样本，避免读回图像改变仪表数值。

![短对比结果，显示各模式的平均帧率和 P95 帧耗时](Docs/GPU-Results.png)

## 看懂数字

| 负载 | 每帧发生什么 |
| --- | --- |
| Still | 预热后保持按钮外观和变换不变 |
| Color | 固定位置、旋转和缩放，仅更新色相与明度 |
| Wave | 同时更新 10,000 个按钮的角度、缩放、颜色 |
| Spin | 保持颜色和大小，只更新旋转 |
| Wave + input | 同一套波浪，每帧再将脚本指针移动 97 格并检查实际命中 |

自动测试每个布局先用真实指针派发路径点击四角及中间五个目标。预热后核对 10,000 个按钮的行为、画布类型和已提交网格中逐个对应的视觉对象，再进入采样。自动动画每个采样帧推进 1/60 秒，让两种空间经历相同轨迹，真实帧率由墙钟测量且不锁帧。交互模式按实际时间播放。

FPS 等于帧数除以这些帧间隔的总和。P50、P95、P99 使用最近秩定义。HTML 汇总会合并各轮原始帧再计算。创建、预热、截图、文件写入和首尾的渲染线程同步都在采样窗口之外。游戏、渲染线程与 GPU 可能并行，三项时间不能相加。右侧仪表展示近期采样，脚本报告才是完整测试窗口。UI 批次和顶点数来自 DreamGUI 的进程级计数，建议独立运行，不要在多个 PIE 视口之间比较。

### 合并上传的范围

插件由 UI 管理器在所属世界的画布更新时合并矩形数据上传。示例只在对应世界设置开关，退出时恢复原值。纯顶点调色会跳过不必要的样式写入。动画和几何没有变化时，画布仍能继续绘制复用的实例流。`uploadKiB` 对应游戏线程提交的传统几何和数据行，`textureRegionKiB` 单列纹理实际更新跨度，`instanceKiB` 单列实例流分配。这些统计存在重叠，均不能直接代替硬件带宽。

## VR 模式

在启用 OpenXR 的构建中，用 `-GalleryWorkshopXR` 进入武器改装工坊，用 `-GalleryLabXR` 进入车展。在 Win64 桌面运行 `Tools/CheckSpatial.ps1 -Executable <游戏路径> -Workshop` 可检查双手柄模拟输入。

在打包的 Win64 示例中用 `-GalleryXRPreview -NoHMD` 检查墙面和桌面凝视，用 `-GalleryXRPreview -GalleryExit -GalleryMotion=Wave -GalleryRenderer=Gpu` 运行一次带截图的自动检查。采样标记为 `preview=1`。在 QuestWall 独立测试包里，墙面在跟踪建立后锚定在前方约 1.7 米，宽 2 米。默认静止。右手 A 切换动画和暂停，B 重新居中，左右扳机或凝视一秒触发点击。首屏在跟踪稳定后每帧增加两行，80 行共 10,000 个按钮完成后开放交互。计时文字与按钮共享一个世界根，墙面每八行使用一个嵌套画布。普通 Screen、World 和 Split 计时不使用这个分区。帧间隔、双眼跟踪信息、GPU 绘制和上传量按两秒窗口独立记录。用 `-DreamXRSmoke` 进入三个大按钮的输入测试，不创建万按钮矩阵。详见 [移动端说明](Tools/Mobile/README.md)。

![桌面 XR 凝视预览，非头显截图](Docs/XR-Preview.png)

## 源码入口

- [GalleryShowcase.cpp](Source/DreamGUI_Gallery/GalleryShowcase.cpp) 管理页面生命周期和快捷键。[GalleryHome.cpp](Source/DreamGUI_Gallery/GalleryHome.cpp) 绘制动态封面。
- [GalleryInspector.cpp](Source/DreamGUI_Gallery/GalleryInspector.cpp) 读取命中对象和渲染统计。[CheckExhibits.ps1](Tools/CheckExhibits.ps1) 独立验证展项、海报导出和演示录制。
- `Source/DreamGUI_Gallery/GalleryButtonWall.cpp` 构建控件树、世界相机与布局，`GalleryLayout.h` 定义矩阵。
- `GalleryAnimation.cpp` 定义 CPU 和 GPU 动画，`GalleryRows.cpp` 设置所属世界的行合并策略，`GalleryXR.cpp` 驱动空间墙面。
- `GalleryComparison.cpp` 执行测试，`GalleryTiming.cpp` 统计并保存数据。
- `GalleryOverlay.cpp` 绘制仪表、模式选择和结果表，`GalleryTour.cpp` 验证完整交互流程。
- `Tools/CreateButtonMap.py` 用 UE 编辑器 Python 生成一次首张地图。地图已纳入版本控制，无需再次生成。脚本拒绝覆盖已有地图。
