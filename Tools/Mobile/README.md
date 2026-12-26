# Android 手机与 Quest 独立运行检查

在 Gallery 根目录用 PowerShell 7.2 或更新版执行。先记录 Gallery 与 DreamGUI 的提交。手机与头显各有一份独立的安装包。

| 配置 | 复用工程 | 测试内容 | 包名 |
| --- | --- | --- | --- |
| Gallery | 当前 Gallery | ETC2，10,000 Buttons，ScreenSpace 和 WorldSpace | `com.typedreammoon.dreamgui.gallery` |
| QuestWall | 当前 Gallery | ASTC，默认启动万按钮墙，另带三目标输入测试 | `com.typedreammoon.dreamguixr.gallerycheck` |
| Quest | 相邻的 DreamGUITestHost，可传 `-TestHost` 目录 | 可选的独立输入测试构建，仅包含 Entry 上的 DreamXRSmoke 面板 | 与 QuestWall 同名，二选一 |

建议手机使用 Gallery，头显使用 QuestWall。两种头显构建共享测试包名，避免相互覆盖。原来的 `com.typedreammoon.dreamguixr.smoke` 继续保留。脚本不创建 Host、不安装、不清空设备日志、不关闭其他应用。

## 直接打包 Gallery 和 QuestWall

```powershell
$paths = @{ Engine='D:\UE_5.8'; Sdk=$env:ANDROID_HOME; Ndk=$env:NDKROOT; JavaHome=$env:JAVA_HOME }
& .\Tools\Mobile\BuildMobile.ps1 -Profile Gallery @paths -Build
& .\Tools\Mobile\BuildQuestWall.ps1 @paths -Build
```

### Quest 武器改装工坊

```powershell
& .\Tools\Mobile\BuildQuestWall.ps1 @paths -Workshop -Build
```

使用现有的 Gallery 和同一个 Quest 测试包名。构建脚本临时写入 `StartInWorkshopXR=True`。省略 `-Build` 可预检配置。工坊与车展只能选一个作为启动页。`-GalleryWorkshopXR` 可在启用了 OpenXR 的构建里直达工坊。显式传入 `-GalleryXRWall` 仍然打开万按钮墙。

模型放在世界空间面板后方。按右手 B 让面板重新对准当前位置和水平朝向。左右扳机都能点击标注、模型和配件列表，按住标注可选择配件。拨右摇杆旋转模型，按 A 拆展或合拢。缩放和拆展只调整模型。查看指标请点顶部的“性能采集”。

桌面可执行 `& .\Tools\CheckSpatial.ps1 -Engine $paths.Engine -Workshop -MobilePreview`。测试为两只手提供姿态，检查世界控件、同帧双手点击、网格拾取、采集及五张截图。ES 3.1 预览不能验证设备跟踪、立体深度、续航或实际帧率。

### Quest 车展入口

同一个工程也能直接进入交互实验室，使用相同的 Quest 测试包名。安装会更新已有的同签名 Gallery 测试应用。以下命令仅构建和验包。

```powershell
& .\Tools\Mobile\BuildQuestWall.ps1 @paths -Inspection -Build
```

`-Inspection` 让打包脚本临时写入 `StartInInspectionXR=True`。不传 `-Workshop` 或 `-Inspection` 时默认启动万按钮墙。在启用 OpenXR 的本地构建中，用 `-GalleryLabXR` 也能直接进入实验室。显式 `-GalleryXRWall` 仍进入万按钮墙。

左右手均可瞄准车身并按下、松开扳机，随后点选扇区。右手摇杆控制展台旋转，A 键拆解或合拢，B 键取消色轮。头显模式让车辆转动，避免强制环绕相机。手柄测试姿态由桌面巡检提供，不能确认头显跟踪与立体显示。

省略 `-Build` 只检查配置。构建前关闭当前工程。若默认 Gradle 缓存不可用，可在该 PowerShell 进程里将 `$env:GRADLE_USER_HOME` 指向可写的 Gradle 8.13 缓存目录。UE 的 Android 打包器从 `Saved/StagedBuilds` 读取 OBB，外部归档写到 `Artifacts/Mobile-*/`。验包脚本拒绝缺少内嵌内容的 APK。

`BuildQuestWall.ps1 -Build` 会暂时启用 OpenXR 和手部跟踪插件，切换应用 ID、移动渲染、启动地图的 XR 模式。它先保存当前工程描述和两份 ini 的原始字节，再在退出时恢复并验证。若构建过程中配置被外部修改，脚本会保留新内容并报告备份位置。备份在 `.tmp/quest-settings-*/`。不要同时启动两个同工程的构建。

默认配置下普通启动或 `RunMobile -Profile QuestWall` 进入按钮墙。右手 A 启动或暂停波浪，B 重新居中，左右扳机和凝视都能点击。头显独立运行时默认静止。可为一轮指定 `-Motion Wave`。在同一个 APK 中，`RunMobile -Profile Quest` 通过 `-DreamXRSmoke` 切到三目标输入面板。两种模式各需一次独立启动。

以下手工设置只在使用单独的 DreamGUITestHost 构建三目标面板时需要。

## 桌面先行验证

```powershell
& .\Tools\CheckSpatial.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe'
& .\Tools\CheckSpatial.ps1 -Engine 'D:\UE_5.8' -MobilePreview
& .\Tools\CheckSpatial.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -CheckStreams
```

第三条用当前 Win64 GPU 路径持续运行 18 秒，检查 2,500、5,000、7,500 三次启动记录、10 个分区、中心凝视点击和预热后至少两个动画窗口。计时文字更新后，按钮实例流应保持零上传。此项检查只保存日志。

第一条用 Win64 打包版模拟摄像机凝视，第二条用同项目 Editor 的 D3D11 ES 3.1 预览验证 CPU 回退。两者都通过 `-NoHMD` 禁用真实头显。默认显式请求 GPU 时钟，分别检查 10,000 个 GPU 绑定和 10,000 个 CPU 绑定，再验证凝视点击和新截图。输出位于 `Saved/Spatial/<批次>/`。这是独立的功能检查，不能证明实际设备的帧率、立体图像、控制器跟踪或移动端图形驱动行为。

## 可选的独立 TestHost 配置

1. 使用具备 Android 支持的已安装 UE 5.8，确认两个工程的插件源码分别对应本轮目标。关闭要构建的工程。准备 Android SDK、NDK 和 JDK。先前 Quest 构建使用 UE 5.8.4、Android SDK 36、NDK r28c、JDK 17。
2. Gallery 保留默认地图 `/Game/Gallery/Maps/L_01_10000Buttons` 和 GalleryGameMode。Quest 保留 `/Engine/Maps/Entry`，在原 Host 临时启用 OpenXR、OpenXRHandTracking，在 DefaultGame.ini 的 `[/Script/EngineSettings.GeneralProjectSettings]` 设置 `bStartInVR=True`。先记录原始配置和本地改动，打包完成后仅撤回本次临时变更，再跑桌面自动化。
3. 检查各自 Config/DefaultEngine.ini 中以下键。每个工程在已有节内合并相应设置。请勿将两种包名同时放进同一工程。

```ini
[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]
PackageName=com.typedreammoon.dreamgui.gallery
bPackageDataInsideApk=True
bBuildForArm64=True
bBuildForES31=False
bSupportsVulkan=True
bSupportsVulkanSM5=False
bUseExternalFilesDir=True
Orientation=Landscape
bPackageForMetaQuest=False
```

Quest 使用相同的 arm64、Vulkan 和单包设置，将上面两项替换为以下包名和开关，并在同一 Android 节内确认 supportedDevices 元数据恰好出现一次。如果已有其他 ExtraApplicationSettings 内容，保留原值并合并。

```ini
PackageName=com.typedreammoon.dreamguixr.gallerycheck
bPackageForMetaQuest=True
ExtraApplicationSettings=<meta-data android:name="com.oculus.supportedDevices" android:value="quest2|questpro|quest3|quest3s" />

[/Script/Engine.RendererSettings]
r.MobileHDR=False
vr.MobileMultiView=True
r.Mobile.UseHWsRGBEncoding=True
```

脚本通过 Development 的 Android Intent `cmdline` 传入 `-DreamXRSmoke`。若还要在头显中直接点图标进入面板，需额外在测试包的 DefaultEngine.ini 的 `[DreamGUI.XRSmoke]` 节设置 `Enabled=True`。

## 构建与 APK 校验

```powershell
$ErrorActionPreference = 'Stop'
$mobile = '.\Tools\Mobile'
& "$mobile\BuildMobile.ps1" -Profile Gallery -DryRun | Format-List
& "$mobile\BuildMobile.ps1" -Profile Quest -DryRun | Format-List

$paths = @{ Engine=$env:DREAMGUI_ENGINE; Sdk=$env:ANDROID_HOME; Ndk=$env:NDKROOT; JavaHome=$env:JAVA_HOME }
& "$mobile\BuildMobile.ps1" -Profile Gallery @paths -Build
& "$mobile\BuildMobile.ps1" -Profile Quest @paths -Build
```

预演的 Issues 仅检查包名、内嵌数据、Quest 开关和 OpenXR 启用状态。正式构建依次执行完整 Win64 Editor、Android arm64 Development、对应地图的 BuildCookRun，归档至 `Artifacts/Mobile-<配置>-<批次>/Android_<格式>/`。脚本核对签名、包名、启动 Activity、原生库和内嵌资源。Quest 另调用插件的 `Tools/Tests/Test-DreamGUIQuestPackage.ps1` 核对 OpenXR 加载器和清单。保存输出的 SHA-256、Activity 和实际插件版本。文件检查无法确定真机运行情况。

如果 Cook 的平台探测遇到其他工程占用 UBT，UE 可能只列出 Windows 目标。脚本仅在退出码为 25 且本次 `AutoSDKInfo.txt` 明确记录 `ConflictingInstance` 时等待 UBT，重新验证 Android SDK，再重试一次 Cook。其他错误仍按原始失败处理。

## 真机采样

仅在目标设备已获授权时安装刚验证的对应 APK，确认包名和版本。若需要保留设备上已有的同名测试包，先停止安装。用当前进程的 `ANDROID_SERIAL` 选定设备，避免把设备标识写入工程、脚本或报告。确认应用已关闭，以便获得全新的进程和启动日志。下例中的 `-Activity` 可按 APK 检查结果覆盖，`-Adb` 可指定 SDK 的 adb.exe。

```powershell
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Batched -DryRun
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Batched -Frames 30 -Warmup 10 -Seconds 120 -Run
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Immediate -Frames 30 -Warmup 10 -Seconds 120 -Run
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Renderer Gpu -Rows Batched -Frames 30 -Warmup 10 -Seconds 120 -Run
# 可另行采集游戏内部画面，这一轮不加入速度对照。
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Renderer Gpu -Frames 10 -Warmup 5 -Shots -Seconds 120 -Run
# 切换到已装有 QuestWall 的目标头显。两次采集之间退出测试应用。
& "$mobile\RunMobile.ps1" -Profile QuestWall -Motion Wave -Renderer Gpu -Windows 12 -Seconds 90 -Run
& "$mobile\RunMobile.ps1" -Profile Quest -Windows 12 -Seconds 90 -Run
```

手机指定 `-Shots` 时，程序在预热阶段调用引擎的游戏截图接口。默认关闭 HUD，右侧为原先预留的仪表区。两种布局各五张截图，独立保存在应用自己的 `Saved/Benchmarks/<批次>/`，和 `frames.csv`、`summary.csv`、`report.json` 在同一目录。采集器只拉取日志。检查截图时，核对该启动的 `GALLERY BEGIN` 与 `GALLERY PASS` 指向同一批次，再检查图像数量、分辨率和实际内容。计时采集不加 `-Shots`，避免读回影响结果。

头显的 `-Windows 12` 表示读完 12 个完整窗口就结束采集，包括前两个预热窗口。每个窗口约两秒。上限 `-Seconds` 还包括启动、跟踪和首屏准备时间。指定窗口数量后提前退出或超时都会记录失败。省略 `-Windows` 时按时长运行。手机按程序自己的 PASS / FAIL 结束。可以先运行 `TestMobileRegression.ps1` 离线测试采集和解析规则。

采集只跟踪启动应用的 PID。同名的 UE 辅助进程按完整包名和父进程区分，出现歧义时停止。读到本次随机 `-GalleryCaptureId` 后才保留测试行和错误标记。输出在 `Saved/Mobile/<批次>/session.log` 和 `summary.json`。启动、连接或采集失败时可能仅留下部分日志。缺失本次标记、采集超时或无法确定应用进程时，不应把旧数据当成本轮结果。离线脚本只检查输入内容，需提供一份已按单次运行分离的日志。

```powershell
& "$mobile\TestMobileLog.ps1" -Profile Gallery -Log $galleryLog -Space Both -Rows Batched -Frames 30 -Warmup 10
& "$mobile\TestMobileLog.ps1" -Profile Quest -Log $questLog -ReportOnly | ConvertTo-Json -Depth 5
```

- 手机只跑一轮，默认隐藏 HUD。每个空间必须创建 10,000 个按钮和一张根画布，命中五个探针，完成 Still、Color、Wave、Spin 和移动指针 Wave，逐帧命中并提交至少 40,000 个顶点，末尾必须有对应 PASS。保留每项 FPS、P95 及原始日志读数。GPU 值为 0 时缺少有效 GPU 计时。脚本指针与手指触摸需要分开验证。单独正常启动后，用手指点中心和边缘并检查波纹、切换与显示。手机不默认运行高内存 Split。
- QuestWall 将头显运行与桌面预览分开，记录双眼、跟踪状态、已提交的按钮面片、点击次数和各运动窗口平均耗时。应确认 10,000 个面片都存在，且至少有一次点击。脚本按播放、暂停和渲染方式分别统计，按帧数加权。新版本的 `LaterSamples` 包含每个窗口自己的 P95、最慢帧、动画更新和管理器耗时。窗口均值和窗口 P95 均不能还原整段逐帧 P95。旧包缺失的字段保留为空。
- 在 Android Vulkan ES 3.1 真机上，交互和 QuestWall 默认使用 GPU 动画，手机自动跑分仍默认 Mesh。用 `-Renderer Mesh`、`-Renderer Instanced` 或 `-Renderer Gpu` 固定路径。`gpu` / `cpu` 表示逻辑绑定数，`animated` 表示每帧实际提交的动画实例，双眼分别提交时可能达到 20,000。`uploads` 以字节/帧计量实例流，不含其他资源上传。显式指定 Gpu 的真机墙需要每个正式窗口均有 10,000 个硬件绑定和实际动画提交。
- 头显保持佩戴并让双手柄处于跟踪区，左右手柄各点击一次，再用头向盯住目标约一秒，移开后重试。判定依据包括 Meta Mobile OpenXR、Vulkan Multi-View、持续双眼跟踪、三种来源的点击和运行错误。前两个窗口单独列出，后续统计为窗口平均帧间隔的中位数和最大值。OpenXR 报错即使恢复也保留失败状态。需在头显内另验两眼画面、遮挡、每次停留仅触发一次及手柄输入。面板数据无法代表手机万按钮测试、逐帧 P95 或 UI 独立 GPU 耗时。
- 默认检查失败会抛错。用 `-ReportOnly` 可保留失败对象继续分析，仍须检查 `Passed` 和 `Issues`。
