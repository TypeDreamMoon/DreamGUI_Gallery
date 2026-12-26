# 暮星 · 武器改装工坊

在展厅首页按 **9**，或从命令行启动 `DreamGUI_Gallery.exe -GalleryExhibit=workshop`。暮星（Vesper）是一件虚构的水晶投射器，机身和四组配件均由工程本身生成。

![在工坊选择晶核和涂装](Exhibits/Workshop.png)

## 在游戏里试

1. 点 **保存对比方案**，再点正中的晶核，换成 **至日**。点配色区的第三枚色板换成松石。
2. 点 **02 前翼**，选 **弦月**。长按或右键点击尾鳍的浮动标签可在模型旁打开快捷菜单。
3. 按 **E** 拆展。点击几何表面或标签选择零件，拖动空白区域旋转，滚轮或加减号缩放。按 **T** 可独立隐藏引线和标注。
4. 按 **B** 对照保存的方案，再按一次回到工作副本。对比时选 **采用此方案** 会用保存的搭配替换工作副本。按 **R** 恢复初始配置。已保存方案在本次运行期间保留，退出游戏后清除。
5. 按 **H** 隐藏界面，点屏幕左上角或再次按 **H** 恢复。按 **P** 保存 SDR 照片到游戏的 `Saved/GalleryPhotos/`，界面会自动恢复。

方向键左右选择部位，上下更换款式。数字 **1**、**2**、**3** 直接选款，空格开关自动旋转。外观评分仅用于演示界面联动。四个部位各三款，搭配六套配色可组合出 **486** 种外观。

[换装](Exhibits/WorkshopFinish.png) · [拆展](Exhibits/WorkshopExploded.png) · [快捷菜单](Exhibits/WorkshopContext.png) · [净屏照片](Exhibits/WorkshopPhoto.png)

## 看一段真实的 UI 记录

- 在 Development 构建的工坊按 **F** 开始，拖动模型、换装，再点左下角 **暂停** 和 **导出**。文件在游戏目录下的 `Saved/DreamGUI/Profiler/`，每次导出使用独立名称。切换语言或检查器时保留同一次采集，离开展项会结束工坊自己发起的采集。
- 用浏览器打开 [Tools/Profile.html](../Tools/Profile.html) 的本地文件，拖入 JSON，选择一张画布。比如输入 `History.` 查看采集条，或查找 `Slot.Wings`。拖动时间轴比较相邻帧。点击热图中的矩形可定位控件，切到「批次」查看材质和拆分原因。导出包含项目内对象路径和显示名，对外分享前应先检查内容。
- 用编辑器的 **Window → DreamGUI Profiler** 可直接录制 PIE 世界。如果游戏里正在录制，点「结束采集」再从编辑器开始新的记录。阈值按帧间隔冻结，UI 更新和布局可能嵌套，采集开销单列。应用 GPU 覆盖整帧，世界控件的矩形热图使用自身画布坐标。热图无法测量 GPU 像素级过绘。
- [工坊内的记录器](Exhibits/WorkshopProfile.png) 展示真实界面计时。[编辑器面板](Exhibits/Profiler.png) 的自动化示例使用独立测试世界和预设的帧间隔来触发长帧冻结。

## 在 3D Designer 摆放按钮

另一个练习关卡 `/Game/Gallery/Maps/L_09_SpatialDesigner` 与默认展厅共用一个工程。它把暮星模型保存成可读顶点的静态网格，四枚换色按钮直接存放在关卡对象上。

1. 在编辑器打开 [L_09_SpatialDesigner](../Content/Gallery/Maps/L_09_SpatialDesigner.umap)，选择 **09 - Vesper - Select for DreamGUI 3D Designer**。打开 **Window → DreamGUI 3D Designer**。
2. 在 **Finishes** 的区域菜单里选一项。用 **W / E / R** 平移、旋转或缩放。**Ctrl + 单击** 吸附到表面，**Ctrl + Shift + 单击** 绑定到选中的网格三角形。选择 **Zone preview** 检查外观。
3. 在 **Arrange all zones** 选布局，先用 **Preview** 看候选位置，确定后点 **Apply to all**。一次撤销可还原整组。改变标签时保留 **Action**，四个动作名分别是 `Moonstone`、`Verdigris`、`Solar`、`Iris`。
4. 点击 **Play** 测试换色。如需保留练习结果，可将关卡另存为新名称。要复现截图，应使用原始关卡的数据和原始区域 ID。

[关卡运行画面](Exhibits/DesignerBench.png) · [3D Designer 布局预览示例](Exhibits/SpatialDesigner.png)

[双手柄桌面预览](Exhibits/WorkshopXR.png) 使用两组模拟控制器姿态，检查两只手在同一帧松开扳机时，选部件和换色两个动作都生效。

## 代码入口

| 文件 | 可复用的部分 |
| --- | --- |
| [GalleryRelicMesh.cpp](../Source/DreamGUI_Gallery/GalleryRelicMesh.cpp) | 机身和四组配件的网格、涂装分区、拆展位移 |
| [GalleryWorkshopGeometry.cpp](../Source/DreamGUI_Gallery/GalleryWorkshopGeometry.cpp) | 复用三角形拾取快照，仅重建更换的部件 |
| [GalleryWorkshopSpatial.cpp](../Source/DreamGUI_Gallery/GalleryWorkshopSpatial.cpp) | 创建空间区域、快捷动作、遮挡提示、避让和批量引线 |
| [GalleryWorkshopProfile.cpp](../Source/DreamGUI_Gallery/GalleryWorkshopProfile.cpp) | 在运行中开启、暂停、导出并安全释放采集会话 |
| [GalleryWorkshopXR.cpp](../Source/DreamGUI_Gallery/GalleryWorkshopXR.cpp) | 世界空间面板、双手射线、模型拾取和重新居中 |
| [GallerySpatialBench.cpp](../Source/DreamGUI_Gallery/GallerySpatialBench.cpp) | 给关卡内的原生组件绑定四个动作 |
| [CreateSpatialBench.py](../Tools/CreateSpatialBench.py) | 初次生成静态网格、材质实例和示例关卡。脚本会拒绝覆盖已有资产 |

## 重跑验证

[冷启动检查](../Tools/CheckFirstFrameText.ps1) 直接打开工坊，核对标题、部件列表、底栏和四个世界空间标签。运行 `& .\Tools\CheckFirstFrameText.ps1 -Executable $game -Scene workshop -Language zh`。下方常规巡检另外检查交互、图像和采集记录。

```powershell
$game = '.\Windows\DreamGUI_Gallery.exe'
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Workshop -Language zh -Movie
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Workshop -Language en -Width 1600 -Height 720
& .\Tools\CheckScenes.ps1 -Executable $game -Scene Designer
& .\Tools\CheckSpatial.ps1 -Executable $game -Workshop
```

将 `$game` 换成实际解压路径，或改用 `-Engine` 指向装有 Gallery 编辑器目标的引擎。录制需要 FFmpeg。工坊巡检通过真实输入队列完成 45 项检查，读取八张渲染图和导出的多画布记录。Designer 另测四次投射点击和四种涂装。在已启用 OpenXR 的构建里，`-GalleryWorkshopXR` 进入双手柄工坊。桌面预览提供模拟姿态，真机使用方式见 [Quest 说明](../Tools/Mobile/README.md#quest-武器改装工坊)。
