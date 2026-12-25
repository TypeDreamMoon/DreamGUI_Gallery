# Android 手机与 Quest 独立运行检查

在 Gallery 根目录用 PowerShell 7.2+ 执行。两个配置使用不同工程、地图和指标。记录两边实际的 DreamGUI 提交及未提交改动，旧 APK 只能作为旧版本的证据。

| 配置 | 复用工程 | 测试内容 | 包名 |
| --- | --- | --- | --- |
| Gallery | 当前 Gallery | ETC2，10,000 Buttons，ScreenSpace 和 WorldSpace | `com.typedreammoon.dreamgui.gallery` |
| Quest | 相邻的 DreamGUITestHost，可传 `-TestHost` 目录 | ASTC，Entry 上的 DreamXRSmoke 世界面板 | `com.typedreammoon.dreamguixr.gallerycheck` |

Quest 使用独立的应用 ID。保留原来的 `com.typedreammoon.dreamguixr.smoke`，不要卸载或覆盖。BuildMobile 只负责本机构建和 APK 校验，RunMobile 只启动已安装的指定应用。默认都只显示计划，显式传 `-Build` 或 `-Run` 才执行。脚本不会创建 Host、修改工程配置、安装 APK、清空 logcat、停止已有游戏或更改设备设置。

## 构建前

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

## 真机采样

仅在目标设备已获授权时安装刚验证的对应 APK，确认包名和版本。若需要保留设备上已有的同名测试包，先停止安装。用当前进程的 `ANDROID_SERIAL` 选定设备，避免把设备标识写入工程、脚本或报告。确认应用已关闭，以便获得全新的进程和启动日志。下例中的 `-Activity` 可按 APK 检查结果覆盖，`-Adb` 可指定 SDK 的 adb.exe。

```powershell
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Batched -DryRun
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Batched -Frames 30 -Warmup 10 -Seconds 120 -Run
& "$mobile\RunMobile.ps1" -Profile Gallery -Space Both -Rows Immediate -Frames 30 -Warmup 10 -Seconds 120 -Run
# 切换到目标头显后再执行
& "$mobile\RunMobile.ps1" -Profile Quest -Seconds 120 -Run
```

采集只跟踪启动应用的 PID。读到本次随机 `-GalleryCaptureId` 后才保留测试行和错误标记。输出在 `Saved/Mobile/<批次>/session.log` 和 `summary.json`。启动、连接或采集失败时可能仅留下部分日志。缺失本次标记、采集超时或无法确定应用进程时，不应把旧数据当成本轮结果。离线脚本只检查输入内容，需提供一份已按单次运行分离的日志。

```powershell
& "$mobile\TestMobileLog.ps1" -Profile Gallery -Log $galleryLog -Space Both -Rows Batched -Frames 30 -Warmup 10
& "$mobile\TestMobileLog.ps1" -Profile Quest -Log $questLog -ReportOnly | ConvertTo-Json -Depth 5
```

- 手机只跑一轮，默认隐藏 HUD。每个空间必须创建 10,000 个按钮和一张根画布，命中五个探针，完成 Still、Color、Wave、Spin 和移动指针 Wave，逐帧命中并提交至少 40,000 个顶点，末尾必须有对应 PASS。保留每项 FPS、P95 及原始日志读数。GPU 值为 0 时缺少有效 GPU 计时。脚本指针与手指触摸需要分开验证。单独正常启动后，用手指点中心和边缘并检查波纹、切换与显示。手机不默认运行高内存 Split。
- 头显保持佩戴并让双手柄处于跟踪区，左右手柄各点击一次，再用头向盯住目标约一秒，移开后重试。判定依据包括 Meta Mobile OpenXR、Vulkan Multi-View、持续双眼跟踪、三种来源的点击和运行错误。前两个窗口单独列出，后续统计为窗口平均帧间隔的中位数和最大值。OpenXR 报错即使恢复也保留失败状态。需在头显内另验两眼画面、遮挡、每次停留仅触发一次及手柄输入。面板数据无法代表手机万按钮测试、逐帧 P95 或 UI 独立 GPU 耗时。
- 默认检查失败会抛错。用 `-ReportOnly` 可保留失败对象继续分析，仍须检查 `Passed` 和 `Issues`。
