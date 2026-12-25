# 交互展厅

[返回工程首页](../README.md) · [English quick start](#english-quick-start) · [控件与运行时 API](#从蓝图或命令行打开) · [自动巡检](#自动巡检)

展厅复用第一张地图与本地玩家的输入系统。只构建当前展项的控件，离开时销毁控件树，保留各页的数值。首次打开首页不会提前分配一万个按钮。语言切换作用于展厅、操作说明和新增的五个展项。原基准仪表沿用英文。

## 从蓝图或命令行打开

选中地图里的 **Gallery Button Wall**，在 Details 面板设置 **Initial Exhibit**。运行时可以调用 `ShowExhibit`，用 `GetCurrentExhibit` 查询。页面切换在下一次 tick 执行，避免在分发点击事件时销毁当前对象。旧的 `SelectSpace`、`SelectMotion`、`ToggleComparison` 会从展厅进入基准。基准运行中请先按 B 停止，再切换页面。

| 参数 | 取值或效果 |
| --- | --- |
| `-GalleryExhibit=` | `home`、`buttons`、`flight`、`motion`、`signals`、`type`、`cargo`，也可用 0 到 6 |
| `-GalleryLanguage=` | `zh` 或 `en`。未指定时按引擎语言选择 |
| `-GalleryRun` / `-GalleryTour` | 自动对比或原有万按钮巡检，绕开展厅 |
| `-GalleryXRPreview` / QuestWall | 空间墙，保持原有凝视与手柄交互 |

```powershell
& .\DreamGUI_Gallery.exe -GalleryExhibit=motion -GalleryLanguage=zh
& .\DreamGUI_Gallery.exe -GalleryExhibit=buttons -GalleryRenderer=Gpu
```

首页的方向键或手柄十字键用于选卡，Enter 或手柄底部面键打开卡片。没有用方向键选卡时，Enter 返回上一次访问的展项。Page Up / Page Down 或手柄肩键切换展项。G、Esc 或手柄右侧面键返回首页。编辑文字期间，应用不会把键入的字母解释为展厅指令。PIE 中 Esc 也可能由编辑器接管。

## 01 · 万按钮矩阵

在首页按 1，或从命令行直接打开 `buttons`。Screen 和 World 各有一张根画布，Split 让每个按钮各占一张根画布。点击左上角的 DreamGUI 或按 G 返回展厅。B 测试期间右下角可取消运行。各路径的计时范围、内存开销和历史结果见[性能记录](Performance.md)。

![万按钮矩阵](GPU-Screen.png)

## 02 · 飞行控制台

油门控制速度，第二个滑杆控制高度。关闭星光轨迹，切换涂装，按下点火按钮。速度、位置、尾焰和充能条都会响应，充能结束前不能重复点火。看[原生控件构造](../Source/DreamGUI_Gallery/GalleryControls.cpp)和[飞行页](../Source/DreamGUI_Gallery/GalleryFlight.cpp)如何组合 `UDreamSlider`、`UDreamToggle` 与 `UDreamProgressBar`。

![飞行控制台](Exhibits/Flight.png)

## 03 · 动画曲线

选择线性、平滑、回弹或弹簧。白点标出当前采样，虚线是线性参考。拖动曲线或下方时间轴停在指定位置，再按空格继续。比较 0.5、1 和 2 倍速下的运动。曲线、方块和拖尾读取同一个进度值，见[动画页](../Source/DreamGUI_Gallery/GalleryMotionLab.cpp)。

![动画曲线](Exhibits/Motion.png)

## 04 · 世界信标

在倾斜的面板上选择信标，或使用“下一个信标”。发送能量脉冲会单独修改选中信标的能量条，满能量后再次发送会重新开始。还可以切换正视、冻结扫描、转到其他展项后再回来检查选择。

[世界信标页](../Source/DreamGUI_Gallery/GallerySignals.cpp)把 2,048 个背景光点和 5 条能量条交给一份 `UDreamWorldBatch`。五个点击区域单独参与世界射线检测。右侧面板在屏幕空间，左侧面板随世界锚点运动。

![真实世界画布上的信标](Exhibits/Signals.png)

## 05 · 海报排版

输入最多 18 个字符，或使用预设标题。调整字号、字重、对齐与配色，长标题会在画板宽度内缩小。“导出 PNG”仅保存画板区域，实际像素尺寸取决于游戏视口。1920 × 1080 下输出 1196 × 744。使用 SDR 视口，每次导出都会生成独立文件，位于运行工程的 `Saved/GalleryPrints/`。打包版从 `Windows/DreamGUI_Gallery/Saved/GalleryPrints/` 查找。

[排版页](../Source/DreamGUI_Gallery/GalleryTypeLab.cpp)使用原生文本输入、字形队列和引擎截图区域。文字留在本次会话中，只有点按导出时才写出海报。

![海报排版](Exhibits/Type.png)

[查看巡检导出的海报 PNG](Exhibits/Poster.png)

## 06 · 拖放背包

将物品拖到装备栏或另一格。也可以先点一格，再点目的地。拖到格子外取消。再次点原格可取消点选。“能量排序”只整理仓库，“一键装备”从全部物品中挑出能量最高的三个。物品的身份与格子分开保存，见[拖放与重排代码](../Source/DreamGUI_Gallery/GalleryCargo.cpp)。

![拖放背包](Exhibits/Cargo.png)

## 查看组件

点击“查看组件”或按 D。标题右侧显示本页主要类型，底栏显示当前展项构建的节点数、最近的 UI 批次数和平均帧间隔。指向控件时还可查看命中空间、控件类型与设计尺寸。按钮墙使用自己的性能仪表。

[检查器](../Source/DreamGUI_Gallery/GalleryInspector.cpp)会从滑块手柄向上查找原生控件。节点数包括隐藏部件。批次计数来自进程级渲染统计，可能包含其他 UI 的贡献。现场读数仅用于观察，正式测量请使用 [RunBenchmark.ps1](../Tools/RunBenchmark.ps1)。

![指向滑块查看所属控件及其尺寸](Exhibits/Inspector.png)

## 自动巡检

```powershell
$game = 'D:\Gallery\Windows\DreamGUI_Gallery.exe'
& .\Tools\CheckExhibits.ps1 -Executable $game -Language zh -Width 1920 -Height 1080
& .\Tools\CheckExhibits.ps1 -Executable $game -Language en -Width 1600 -Height 720
& .\Tools\CheckExhibits.ps1 -Executable $game -Language zh -Width 1280 -Height 720 -Movie
```

也可用 `-Engine` 指定已构建的 UE 5.8 引擎目录，运行编辑器的 `-game` 模式。追加 `-DryRun` 可预览命令。[检查脚本](../Tools/CheckExhibits.ps1)独立核对退出码、日志、截图数量、分辨率和画板裁剪。每轮在工程的 `Saved/ExhibitChecks/<批次>/` 写出日志和 11 张图像。

[交互脚本](../Source/DreamGUI_Gallery/GalleryExhibitTour.cpp)通过 DreamGUI 输入管线和游戏视口验证导航、拖动、模拟触摸、原生键盘焦点、世界射线、背包物品守恒和返回状态。录制额外依赖 FFmpeg，截取展厅和五个新展项的 600 帧实际渲染结果，按 30 FPS 编码为无声 `Exhibits.mp4`。截图与录制均独立于性能基准，原始序列保存在游戏自己的 `Saved/ExhibitTour/`。

## English quick start

Clone with submodules and build the Gallery editor target using Unreal Engine 5.8. Open the project and press Play. You can also launch the packaged game with `-GalleryLanguage=en`. Select one of the six cards with a pointer, keys 1–6, or arrows and Enter. Press G to go home, Page Up or Page Down to switch scenes, R to reset a lab and D to inspect the current UI. The benchmark keeps its own keyboard shortcuts.

Try dragging the throttle, scrubbing the easing graph, clicking a tilted world beacon, editing and exporting a poster, or swapping two inventory slots. The selection and settings in each lab survive navigation during the same session. Run `-GalleryExhibit=buttons` to go directly to the original benchmark.

![The six interactive exhibits in English](Exhibits/English.png)
