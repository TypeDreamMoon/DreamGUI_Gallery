# 交互展厅

[返回工程首页](../README.md) · [English quick start](#english-quick-start) · [控件与运行时 API](#从蓝图或命令行打开) · [自动巡检](#自动巡检)

展厅复用第一张地图与本地玩家的输入系统。只构建当前展项的控件，离开时销毁控件树，保留各页的数值。首次打开首页不会提前分配一万个按钮。语言切换作用于展厅、操作说明和另外八个展项。原基准仪表沿用英文。

## 从蓝图或命令行打开

选中地图里的 **Gallery Button Wall**，在 Details 面板设置 **Initial Exhibit**。运行时可以调用 `ShowExhibit`，用 `GetCurrentExhibit` 查询。页面切换在下一次 tick 执行，避免在分发点击事件时销毁当前对象。旧的 `SelectSpace`、`SelectMotion`、`ToggleComparison` 会从展厅进入基准。基准运行中请先按 B 停止，再切换页面。

| 参数 | 取值或效果 |
| --- | --- |
| `-GalleryExhibit=` | `home`、`buttons`、`flight`、`motion`、`signals`、`type`、`cargo`、`harbor`、`lab`、`studio`、`workshop`，也可用 0 到 9。第 8 项包含两种呈现方式 |
| `-GalleryLanguage=` | `zh` 或 `en`。未指定时按引擎语言选择 |
| `-GalleryRun` / `-GalleryTour` | 自动对比或原有万按钮巡检，绕开展厅 |
| `-GalleryXRPreview` / 默认 QuestWall | 空间墙，保持原有凝视与手柄交互 |
| `-GalleryLabXR` | 启用 OpenXR 的同一工程进入手柄射线车展 |
| `-GalleryWorkshopXR` | 使用双手柄选择工坊配件，右摇杆旋转，A 拆展，B 居中 |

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

## 07 · 灯塔海湾

首页按 7，或用 `-GalleryExhibit=harbor`。拖动海面改变观察方向，滚轮或左下角的加减按钮控制距离。点击灯塔、风车和船上的标签分别控制光束、叶轮和航行。按 N 在白天和夜晚之间过渡，空格切换自动环绕。按 H 隐藏操作界面，再按 H 或轻触左上角恢复。

![白天的两座岛和三个可点击标签](Exhibits/Harbor.png)

[海湾场景](../Source/DreamGUI_Gallery/GalleryHarborScene.cpp)把岛屿、帆船和灯塔装在一个临时 Actor 下。三个 `WorldSpace_DreamUI` 根画布跟随场景锚点，使用场景深度遮挡像素。另用简化的地形和建筑包围盒停用被遮住的点击目标。它们适合这个小场景，复杂关卡需要按自己的几何设置遮挡查询。

[查看夜景](Exhibits/Night.png) · [灯塔材质](../Tools/Harbor/Paint.ush) · [海面材质](../Tools/Harbor/Sea.ush)

## 08 · 跑车定制展厅

首页按 **8** 默认进入黑色摄影棚。点击前盖、车顶、车门的漆面或车尾，色轮会在命中位置逐片展开。指向扇区查看颜色，点选后观察新漆从该位置铺开。点圆心、点空处或按 Esc 可以取消。点轮胎切换轮毂配色。拖动时镜头绕车移动，滚轮或加减按钮调节距离。

![命中前盖后，世界空间色轮在选取点展开](Exhibits/LabWheel.png)

| 交互实验室 | 操作 |
| --- | --- |
| `-GalleryExhibit=lab` | 直接进入实验室，也可以用 `car` 或 `8` |
| Tab 或切换到展台 | 在摄影棚与原有精调展台间切换，保留颜色、轮毂和漆面 |
| E 或拆解 | 将前盖、两扇门、四个轮组和尾翼与车身分离。单击零件或编号查看参数，再按 E 合拢 |
| T 或标注 | 切换地面角度、车轮直径、车门上扬范围等标记 |
| O、L、M | 分别控制车门、车灯和漆面。车灯开关控制灯组和地面光斑 |
| 空格、滚轮、方向键 | 自动环绕、改变距离、调整相机 |
| P、H、D | 保存照片、隐藏界面、查看组件。净屏时再按 H 或轻点左上角恢复 |
| G、R | 回首页或重置当前模式 |

**试试扩散方向。** 先从红车的前盖选离子蓝，然后转到车尾，从尾灯下方的漆面选翡翠青。玻璃和未喷漆的饰件会阻挡射线。一次过渡约一秒，结束后可以再次选色。

| 从前盖开始 | 从车尾开始 |
| --- | --- |
| ![蓝色先覆盖前盖](Exhibits/LabFrontWave.png) | ![青色先覆盖车尾](Exhibits/LabRearWave.png) |

![拆展状态下的车轮说明和四组引线](Exhibits/LabExploded.png)

[查看开门效果](Exhibits/LabDoors.png) · [Quest 构建和输入](../Tools/Mobile/README.md) · [DreamGUI 表面交互接口](https://github.com/TypeDreamMoon/DreamGUI/blob/6022b0fbebe0b5a08062054bfc9aa5c6d5349413/Docs/concepts/world-space.md#inspecting-an-object-in-the-level)

### 怎样把菜单放在点选处

1. [车身组件](../Source/DreamGUI_Gallery/GalleryStudioParts.cpp)按部件建立一次三角形索引。每次拾取都使用当前刚体变换。先找最近的面，再看材质标签。倒影没有拾取索引。变形网格需要重建快照。
2. [色轮](../Source/DreamGUI_Gallery/GalleryInspectionRing.cpp)使用 `UDreamRingMenu` 的扇区命中和 `FDreamRingReveal` 的显示进度。把局部交点随部件变换回世界空间，将面向镜头的菜单沿视线稍微前移。收起过程中关闭该画布的输入。
3. [车漆材质](../Tools/Studio/Body.ush)读取 UV1 和 UV2 里的装配坐标及命中点。只有车漆面混合新旧颜色，车窗、轮胎、刹车盘和座舱保留自己的材质。摄像机移动不会改变扩散中心。
4. [标注](../Source/DreamGUI_Gallery/GalleryInspectionGuides.cpp)用 `FDreamWorldGuide` 和 `UDreamWorldBatch` 绘制弧线与刻度。地面标记、轮圈、铰链和拆展引线都有自己的空间位置。[控制器](../Source/DreamGUI_Gallery/GalleryInspectionXR.cpp)先处理世界控件命中，再决定是否点车身。

### 精调展台

用 `-GalleryExhibit=studio` 或 `-GalleryExhibit=showroom` 直达原有展台。车身和车门共用一个动态材质实例。点右边的八枚色板，或者在下方彩色带上拖动，标题处会显示自选颜色的 RGB 十六进制值。切换亮面和哑光，比较高光的位置与宽度。还可以单独切换轮毂、前后灯组和两扇车门。

![AURA GT 展台与倾斜的世界空间配色板](Exhibits/Studio.png)

| 操作 | 效果 |
| --- | --- |
| 在车展中按 1 到 8 | 按色板顺序选择预设车漆 |
| 按 M、L、O | 分别切换漆面、车灯和车门 |
| 拖动空白处、车身，或使用方向键 | 水平转动展台，垂直改变相机俯仰 |
| 滚轮或展台下方的加减按钮 | 拉近或拉远 |
| 空格或自动旋转 | 切换转盘。底部还提供正面、侧面与车尾视角 |
| D | 打开检查器。指向色板或视角按钮时，底部会显示 WORLD |
| H | 收起界面。按 H 或点击左上角恢复 |
| P 或保存照片 | 在 SDR 视口中保存当前车辆的无界面 PNG，完成后恢复操作面板 |
| G 或左上角返回 | 回到首页，保留本次运行的颜色、漆面和镜头设置 |

![自选车漆的无界面拍照结果](Exhibits/StudioPhoto.png)

打包版输出目录为 `Windows/DreamGUI_Gallery/Saved/GalleryPhotos/`，编辑器运行时为 `Saved/GalleryPhotos/`。文件名包含颜色、时间和独立编号。车辆照片只包含游戏视口。照片记录当前配色，退出游戏后不会自动保存配置。

### 从实现入手

- [展牌和输入](../Source/DreamGUI_Gallery/GalleryStudio.cpp)在三个不同平面上创建品牌墙、车漆展牌和视角控制台。后两者通过 `UDreamCanvas` 的世界空间射线交互。色带使用按下时的平面坐标，指针移出色带后仍可拖动。应用导航放在屏幕层。
- [场景和相机](../Source/DreamGUI_Gallery/GalleryStudioScene.cpp)把驾驶舱、车身和四只轮毂装到转盘。车门围绕各自铰链转动。镜像模型跟随转盘，在半透明地台下形成倒影。
- [车身轮廓](../Source/DreamGUI_Gallery/GalleryStudioShell.cpp)、[门与座舱](../Source/DreamGUI_Gallery/GalleryStudioCabin.cpp)、[轮毂](../Source/DreamGUI_Gallery/GalleryStudioWheel.cpp)和[车灯](../Source/DreamGUI_Gallery/GalleryStudioLights.cpp)都用程序化网格构造。模型为原创概念车。
- [车漆着色](../Tools/Studio/Body.ush)用曲面法线、视线和展厅灯带的解析反射塑造高光。这个样例展示交互，颜色和反射用于视觉预览。修改 `.ush` 后可使用 [材质生成脚本](../Tools/CreateGalleryMaterials.py) 在编辑器中重新生成材质。仓库提供可直接烘焙的材质资产。

```powershell
$root = (Get-Location).Path
& 'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$root\DreamGUI_Gallery.uproject" -run=pythonscript "-script=$root\Tools\CreateGalleryMaterials.py" -NoSound -NoHMD -unattended -nop4 -nullrhi
```

## 09 · 武器改装工坊

[![暮星 · 拆展与配件面板](Exhibits/WorkshopExploded.png)](Workshop.md)

按 **9** 或启动 `-GalleryExhibit=workshop`。点击晶核、前翼、尾鳍和握柄换装，按住标注打开快捷菜单。按 **B** 对比搭配，**E** 拆展，**F** 采集 UI，**P** 保存照片。在 [工坊指南](Workshop.md) 中可找到可编辑的第二张关卡、Profiler 记录回放和 XR 检查方法。

## 查看组件

点击“查看组件”或按 D。底栏显示当前展项构建的节点数、最近的 UI 批次数和平均帧间隔。指向控件时还可查看命中空间、控件类型与设计尺寸。按钮墙使用自己的性能仪表。

[检查器](../Source/DreamGUI_Gallery/GalleryInspector.cpp)会从滑块手柄向上查找原生控件。节点数包括隐藏部件。批次计数来自进程级渲染统计，可能包含其他 UI 的贡献。现场读数仅用于观察，正式测量请使用 [RunBenchmark.ps1](../Tools/RunBenchmark.ps1)。

![指向滑块查看所属控件及其尺寸](Exhibits/Inspector.png)

## 自动巡检

要检查首次出现的文字，请使用 [首帧文字检查](../README.md#首帧文字检查)。常规巡检中的稳定截图会等待异步字形任务，无法判断首次显示时有没有缺字。

```powershell
$game = 'D:\Gallery\Windows\DreamGUI_Gallery.exe'
& .\Tools\CheckExhibits.ps1 -Executable $game -Language zh -Width 1920 -Height 1080
& .\Tools\CheckExhibits.ps1 -Executable $game -Language en -Width 1600 -Height 720
& .\Tools\CheckExhibits.ps1 -Executable $game -Language zh -Width 1280 -Height 720 -Movie
```

也可用 `-Engine` 指定已构建的 UE 5.8 引擎目录，运行编辑器的 `-game` 模式。追加 `-DryRun` 可预览命令。[检查脚本](../Tools/CheckExhibits.ps1)独立核对退出码、日志、截图数量、分辨率和画板裁剪。每轮在工程的 `Saved/ExhibitChecks/<批次>/` 写出日志和 11 张图像。

[交互脚本](../Source/DreamGUI_Gallery/GalleryExhibitTour.cpp)通过 DreamGUI 输入管线和游戏视口验证导航、拖动、模拟触摸、原生键盘焦点、世界射线、背包物品守恒和返回状态。录制额外依赖 FFmpeg，截取展厅和 02 到 06 展项的 600 帧实际渲染结果，按 30 FPS 编码为无声 `Exhibits.mp4`。截图与录制均独立于性能基准，原始序列保存在游戏自己的 `Saved/ExhibitTour/`。

### 3D 场景验证

```powershell
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Workshop -Movie
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Designer
& .\Tools\CheckSpatial.ps1 -Executable $game -Workshop
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Lab -Language zh -Movie
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Studio -Language zh -Width 1920 -Height 1080
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Harbor -Language en -Width 1600 -Height 720
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Studio -Movie
```

[巡检脚本](../Tools/CheckScenes.ps1)会检查运行日志、世界空间输入、渲染尺寸和实际变化的颜色。结果位于 `Saved/SceneChecks/`。Lab 额外检查两次换漆的局部起点，并从前后画面分别采样，验证中途只有部分车身变色、两次扩散先覆盖的位置相反。控制器测试给真实的射线组件提供桌面模拟姿态。要确认双眼显示、手柄追踪与触觉，需要在真机验证。

Lab 和 Studio 都可以追加 `-Movie` 生成 20 秒无声视频，编码依赖 FFmpeg。原始序列保存在运行程序的 `Saved/LabTour/` 或 `Saved/StudioTour/`。这些巡检独立于万按钮压力测试。

## English quick start

Clone with submodules and build the Gallery editor target using Unreal Engine 5.8. Open the project and press Play. You can also launch the packaged game with `-GalleryLanguage=en`. Select one of the nine exhibits with a pointer, keys 1–9, or arrows and Enter. Press G to go home, Page Up or Page Down to switch scenes, R to reset a lab and D to inspect the current UI. The benchmark keeps its own keyboard shortcuts.

Press **9** on the home screen to try the [Vesper workshop](Workshop.md). Select a part on the model or hold a label for quick swaps. Mix four groups of three designs with six finishes. Pin a design and press B to compare. Press F to record, pause and export. Open a local copy of [Profile.html](../Tools/Profile.html) to inspect the JSON. The separate `L_09_SpatialDesigner` level has editable, working finish buttons. Select Vesper and open **Window → DreamGUI 3D Designer**.

Press **8** on the home screen for the AURA GT inspection room. Tap the bonnet or the rear bodywork to place a colour wheel. Choose a wedge and watch the new colour travel from the picked point. Tap the centre to cancel. Drag to orbit, tap a wheel to change rims and press E to separate the parts. Pick a label to inspect it. T toggles the guides. Press Tab to switch to the original showroom with its custom hue strip. Use M for the finish, L for the lamps and O for the doors. Press P to save an SDR PNG in `Saved/GalleryPhotos/`.

Press **7** on the home screen to visit Beacon Bay, toggle the light, stop the windmill and set the boat in motion. Press N to switch between day and night.

Try dragging the throttle, scrubbing the easing graph, clicking a tilted world beacon, editing and exporting a poster, or swapping two inventory slots. The selection and settings in each lab survive navigation during the same session. Run `-GalleryExhibit=buttons` to go directly to the original benchmark.

![The nine interactive exhibits in English](Exhibits/Gallery09EN.png)
