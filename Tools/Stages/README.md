# Gallery 阶段报告

使用 PowerShell 7.2 或更新版，从项目根目录运行。一次生成一个可离线打开的 HTML 文件。报告只读取已有采样，不启动 UE。样本可由 [RunBenchmark.ps1](../RunBenchmark.ps1) 生成。

## 清单和命令

将下例保存为 `Saved/stages.json`，把示例批次替换为实际目录名。阶段 0 先列逐次上传，再列合并上传。以后每一阶段可以追加一个或多个变体。

```json
{
  "runs": [
    {"stage": 0, "name": "原版逐次", "source": "20261224-184905-f2581858/Immediate", "revision": "5e19484"},
    {"stage": 0, "name": "原版合并", "source": "20261224-184905-f2581858/Batched", "revision": "5e19484"},
    {"stage": 1, "name": "阶段一", "source": "example-01/Native", "shots": false, "workload": "full"},
    {"stage": 2, "name": "简化演示", "source": "example-02/Gpu", "shots": false, "workload": "demo", "note": "演示不同负载的显示方式"}
  ]
}
```

```powershell
pwsh -NoProfile -File .\Tools\Stages\NewStageReport.ps1 -Manifest .\Saved\stages.json -Output .\Saved\stages.html
```

- `source` 为相对 `Saved/Comparisons` 的两层目录名，使用字母、数字、连字符或下划线。每个变体应有原始 `frames.csv`、`summary.csv`、`report.json`。用 `-Comparisons` 指定其他根目录。输出父目录需已存在，已有文件会拒绝覆盖。
- `stage` 从 0 开始递增，同一阶段可以重复。默认选择阶段 0 第一条开启合并上传的记录，若没有则选首条。也可在所有阶段 0 的记录间切换。前阶段取当前阶段之前的最后一条记录，建议把实际继承的变体放在该阶段末尾。
- `workload` 默认为 `full`，表示调用方确认负载同等。按钮数量相同仍可能有视觉、更新频率或输入路径差异。语义改变或尚未确认等价时，请明确填入不同标记并用 `note` 解释。标记区分大小写。
- 截图状态优先从批次目录的 `runs.json` 按 `folder` 读取。缺少对应条目时可显式填写布尔值 `shots`。Trace 默认按变体目录中是否存在 `gallery.utrace` 判断，归档时若省略了跟踪文件，请补 `trace: true`。与已有记录冲突的声明会报错。
- `name`、`source`、`workload`、可选的 `revision` 和 `note`、硬件型号与测试设置将出现在页面中。仅填写可公开的简短文本。页面不嵌入日志、机器目录、`runs.json` 中的原始路径或整个输入清单。

## 看懂报告

先选布局、负载和帧预算。主表可切换 FPS、均值、P95、P99。绿色正值表示改善，FPS 使用当前值除以参照再减一，耗时使用一减当前值与参照的比。展开「全部布局与负载的改善率」可以按原始或前一阶段查看各项变化，点击左侧负载可定位到对应主表。

比较前核对 CPU、GPU、引擎、构建配置、二进制类型、RHI、分辨率、矩阵、HUD、自动分层、已记录的显示及 DreamUI 控制变量、预热和采样帧数、轮数、测试顺序、截图和跟踪状态。上传模式是实验变量。条件或负载标记不同、截图状态未知时保留实测值，禁用相应的百分比。操作系统、驱动版本、其他进程及像素等价性仍需另行确认。

- 按轮验证帧序号、点击、命中、画布、逻辑顶点、批次与行合并。以原始 CSV 复算 FPS、均值、最近秩分位数、最长帧、GT、RT、动画耗时与有效 GPU 样本，核对 JSON 及汇总 CSV。结构残缺、非有限数或超出记录精度的差异会中止生成。
- 合并各轮原始帧后重算分位数和 FPS。达标率直接比较每帧与 1000 ÷ Hz，无需对齐显示器刷新率。GPU 样本为空时不补零。GT、RT 和 GPU 可能重叠。
- UI 批次、写入、上传量和其他计数取等长各轮的每帧均值再平均。点击校验、指针命中、Flush 取合计。进程工作集取各轮末读数的平均，进程峰值取最大值。逐轮构建耗时可能来自同一棵复用的按钮树。
- 支持额外的每帧字段 `rayQueries`、`rayVisuals`、`rayTested`、`rayGatherMs`、`rayBuilds`、`rayReuses`、`instances`、`instanceDraws`、`instanceSections`、`gpuAnimated`、`textureRegions`、`textureCommands`。从 `report.json` 读取，某轮缺失时该组汇总留空。

## 对比截图

在同一设备用相同分辨率和运动方式运行两次 `RunBenchmark.ps1 -Shots -NoHUD`，保留 `runs.json` 所指的游戏原图目录。使用装有 NumPy 和 Pillow 的 Python 3 运行以下命令。

```powershell
python -B Tools/Stages/CompareGalleryCaptures.py Saved/Comparisons/参考批次/Batched Saved/Comparisons/候选批次/Batched Saved/visual-comparison.json
```

默认要求逐像素 RGB 相等。文件仅在输出路径不存在时写入。加 `--measure` 只记录差异，适合核对 GPU 与 CPU 的边缘舍入偏差。每项列出变化像素数、任一通道差值超过 8 的像素数、最大通道差、所有像素和通道的平均绝对误差及 PNG 的 SHA-256。不会缩放、对齐或重写原图。拍摄时刻位于采样窗口之前，命中与逐帧运动仍需单独检查。

## 回归检查

选一个含完整 Immediate 与 Batched 的历史批次。脚本在 `.tmp/stage-report-check` 的独立子目录内测试聚合、达标率、缺失 GPU、可选字段、脱敏、覆盖保护、坏帧、汇总矛盾和路径拒绝，结束时只移除该次的测试副本。

```powershell
pwsh -NoProfile -File .\Tools\Stages\TestStageReport.ps1 -Batch .\Saved\Comparisons\20261224-184905-f2581858
```
