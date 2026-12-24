# DreamGUI Gallery

面向 Unreal Engine 5.8 的可交互 UI 基准项目。第一张地图 **01 · 10,000 Buttons** 在相同分辨率、矩阵和动画轨迹下，对比屏幕 UI、共用世界画布和每按钮独立世界画布的开销。

[查看 Win64 1080p 实测和测试条件](Docs/Baseline.md) · [运行对比](#重复测试) · [快捷键](#第一张地图)

![10,000 个真实 DreamGUI 按钮组成的波浪](Docs/Screen.png)

## 快速体验

有打包版时，在 Windows 上完整解压，运行根目录的 `DreamGUI_Gallery.exe`，保留同级的 `Engine` 和 `DreamGUI_Gallery` 文件夹。先点任意按钮看波纹，按 `2` 进入世界空间，按 `T` 切换透视，再按 `B` 比较两种空间。当前测试环境使用 Win64 Development 和 D3D12。

## 从源码运行

1. 准备 Unreal Engine 5.8 和 Visual Studio 的 C++ 游戏开发工具。本机验证使用 UE 5.8.4 和 Visual Studio 2022。
2. 在项目根目录用 PowerShell 7.2 或更新版执行下方命令来初始化子模块并构建。将引擎目录替换为本机路径。
3. 打开 `DreamGUI_Gallery.uproject` 并点击 **Play**。默认地图是 `/Game/Gallery/Maps/L_01_10000Buttons`。关卡保存一个可编辑的 Gallery Button Wall 场景对象，10,000 个控件在运行时创建。

```powershell
git submodule update --init Plugins/DreamGUI
pwsh -NoProfile -File .\Tools\BuildGallery.ps1 -Engine 'D:\UE_5.8'
```

在已装好子模块的本地工作区可以直接构建。给构建命令加 `-Package` 会生成 Win64 Development 游戏，位置在 `Artifacts/Build-*/Windows/`。使用该目录下的 `DreamGUI_Gallery.exe`，分发时保留整个 Windows 目录。

### 依赖和发布

插件来自 [DreamGUI](https://github.com/TypeDreamMoon/DreamGUI)。本次基准固定在 `5e19484ea3cbdead686c41fd6c19d8054855681a`。发布 Gallery 前，应先确认该对象在插件远端可获取，或者更新子模块指针并重新跑基准。仅上传父仓不会上传子模块对象。

如果该提交尚未公开，可以在一个**尚未初始化子模块的全新克隆**中，用公开分支上的父版本尝试构建。该方式会使子模块版本与记录值不同，结果必须标注实际插件版本。切勿覆盖已有的插件工作区。

```powershell
git clone https://github.com/TypeDreamMoon/DreamGUI.git Plugins/DreamGUI
git -C Plugins/DreamGUI switch --detach 0a8ffba7c
```

## 第一张地图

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
| `H` | 显示或隐藏右侧仪表和页眉 |
| `B` | 启动对比或取消。默认比较 Screen 与 World，从 Split 启动时包含三种模式 |
| `R` | 在对比完成后显示或收起结果表。点击表格也能关闭，切换场景或动画后可查磁盘上的报告 |

每格都是一个运行时 `UDreamWidget`，有独立的 `UDreamRectBlock` 外观、`UUIButton` 按钮行为和悬停、按压、点击回调。按钮总数是 125 × 80。右侧控件使用独立的事件组件。三个布局都使用相同的矩阵坐标和颜色函数。

**Split 的内存开销**　普通对比只用 Screen 和 World。Split 是极限测试，每个按钮独占一张画布。当前插件为每张画布预留裁剪纹理，10,000 张的 CPU 像素副本合计约 4.88 GiB，另有图形资源与引擎本身的占用。若机器内存紧张，保留默认的 `-Space Both` 即可。

![世界空间透视与仪表](Docs/World.png)

## 重复测试

关闭同一项目的其他游戏和编辑器进程，尽量避免同时编译或运行其他 GPU 负载。下例在打包版上进行两轮比较。将 `-Executable` 换成 `-Engine 'D:\UE_5.8'` 可以用编译好的编辑器二进制运行 `-game`。

```powershell
pwsh -NoProfile -File .\Tools\RunBenchmark.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -Space All -Rows Both -Width 1920 -Height 1080 -Warmup 40 -Frames 120 -Rounds 2 -NoHUD
```

- `-Space Screen|World|Both|Split|All` 选择布局。`Both` 只比较两种单画布路径。
- `-Rows Immediate|Batched|Both` 选择矩形上传路径，每条路径独立启动进程。交互模式默认开启合并。
- `-Shots` 在各项预热前截图。`-Trace` 写 Unreal Insights 跟踪，包含 `Gallery.<空间>.<动画>[.Input].R<轮数>` 区间。`-NoLayers` 仅禁用按钮自己的自动 Render Layer 晋升。
- 同时使用 `-Shots -NoHUD -Rows Both` 时，脚本会按测试项核对两次截图的 SHA-256，写出 `captures.csv`。任一对应 PNG 不同就会报错，便于检查截图。原图目录记录在 `runs.json` 的 `original` 字段里。
- 用 `-DryRun` 打印命令。只测屏幕空间、合并上传时可用 `-Space Screen -Rows Batched -Warmup 10 -Frames 30` 快速验证。

脚本复核实际点击、采样帧数、画布数量、分位数、帧率与绘制几何。通过后打开项目 `Saved/Comparisons/<批次>/index.html` 查看交互报告，或查看 `comparison.md`。每个子目录提供 `frames.csv`、`summary.csv`、`report.json` 和日志。游戏内按 B 产生的独立记录在游戏自身 `Saved/Benchmarks/<时间戳>/` 下。

HTML 可切换负载、上传方式、画布以及 60 / 90 / 120 Hz 帧预算。展开「查看各轮波动与构建开销」可以看到逐轮 FPS、P95 和按钮树构建时间。每个预算百分比代表实测帧中不超过对应时间上限的比例，显示器无需使用对应刷新率。

第二轮反向遍历空间，前一轮结尾和后一轮开头的相同布局会复用画布，同时重新做点击和绘制校验。构建时间沿用上一次创建按钮树的读数。切出 Split 时，独立游戏在帧末请求一次垃圾回收。Windows 上的 `processMiB` 和 `peakProcessMiB` 记录采样结束时的进程工作集和启动以来的工作集峰值，包含引擎本身。

### 回放与交互检查

```powershell
pwsh -NoProfile -File .\Tools\CheckGallery.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -Movie
```

这个脚本从屏幕空间出发，依次点按按钮、切换动画、暂停和恢复、倾斜世界画布、切换上传方式、运行短对比、关闭结果、切换 Split 并检查快捷键。它使用游戏的输入路径，不移动桌面鼠标。截图和运行日志放在项目 `Saved/Tours/<批次>/`。加 `-Movie` 需要 PATH 里有 FFmpeg，可额外录制 240 帧、8 秒的无声视频。原始 PNG 序列在游戏目录的 `Saved/GalleryTour` 中。

以下截图演示游戏内的短对比表。窗口使用 30 个采样帧，HUD 开启。录制视频时，右侧读数固定为各段录制前 64 帧的样本，避免读回图像改变仪表数值。

![短对比结果，显示各模式的平均帧率和 P95 帧耗时](Docs/Results.png)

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

示例在所属世界的 DreamGUI 根画布更新前，找到默认矩形数据纹理所对应的行存储，调用 `PrepareForBatchUpdate`，在同一世界的 `OnWorldPostActorTick` 里 `Flush`。只有本示例开启的批次会由它结束。该操作影响当前世界中共用此存储的矩形，基准关卡刻意不放其他业务 UI。切回 Immediate 可直接测量插件原有行为。它不改变按钮总数、指针路径和每格动画，不保证所有布局都能提速。

## 源码入口

- `Source/DreamGUI_Gallery/GalleryButtonWall.cpp` 构建控件树、世界相机与布局，`GalleryLayout.h` 定义矩阵。
- `GalleryAnimation.cpp` 定义外观与运动，`GalleryRows.cpp` 实现可选的按帧合并。
- `GalleryComparison.cpp` 执行测试，`GalleryTiming.cpp` 统计并保存数据。
- `GalleryOverlay.cpp` 绘制仪表、模式选择和结果表，`GalleryTour.cpp` 验证完整交互流程。
- `Tools/CreateButtonMap.py` 用 UE 编辑器 Python 生成一次首张地图。地图已纳入版本控制，无需再次生成。脚本拒绝覆盖已有地图。
