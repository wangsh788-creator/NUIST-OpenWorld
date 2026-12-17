# 从源码运行《宁六路 219 号》

本项目面向 Windows x64。以下命令在仓库根目录用 Windows PowerShell 5.1 或 PowerShell 7 执行。仓库已附带运行所需的场景、导航、贴图、[相册图片](Aerials.md)和音频。编译游戏无需另装 Python、Node.js 或下载原尺寸照片。运行完整测试时，四组角色测试用 Python 3 标准库读取骨架和网格，河岸和取景测试还要安装下列几何处理依赖。

## 准备资源

```powershell
.\tools\prepare-source.ps1
.\tools\prepare-source.ps1 -CheckOnly
```

[准备脚本](../tools/prepare-source.ps1)按清单把 `Play` 下的 130 个文件同步到 `Unreal/Content/Campus`，其中有 12 个场景和数据文件、35 张贴图、49 张相册图片和 34 个 WAV。脚本按 SHA-256 比对源文件和副本，另检查 `Unreal/Content/Runtime` 中 7 个材质和 34 个音频包的文件头。第二条命令只读复查，成功时显示 `Copied 0`。

校园网格以 `Play/assets/terrain.bin.gz` 存入 Git，大小与 SHA-256 记录在同目录的 `terrain.source.json`。第一次运行准备脚本时会在本地展开 `terrain.bin` 并逐字节校验。发行包只使用展开后的文件。普通编译无需安装几何生成工具。

修改资源时以 `Play` 为准，改完重新同步。改动 WAV 后，还要按[开发指南](Development.md#更新音频和材质)重新导入 UE 音频包。UE 会将整个 `Campus` 目录复制到游戏包。如果脚本报告清单外的文件，先把它移到目录外再重试。出现文件头错误时，请检查下载是否完整。

## 编译并启动

如果 UnrealBuildTool 报 `has banned the MSVC 14.51`，请在 Visual Studio Installer 的「单个组件」中加装 x64/x86 的 MSVC 14.50 工具链，保留原有工具链即可。已有 UE AutoSDK 目录的环境也可以先在当前 PowerShell 会话中设置 `$env:UE_SDKS_ROOT`，指向包含 `HostWin64` 的 SDK 根目录。编译日志中的 `Using Visual Studio` 一行会显示实际工具链。

安装 Unreal Engine 5.9 和 Visual Studio 或 Build Tools，勾选 MSVC x64 工具链与 Windows SDK。本版编译使用 MSVC 14.50.35740 和 Windows SDK 10.0.26100.0。游戏界面优先使用 Windows 自带的微软雅黑和微软雅黑粗体。

[工程文件](../Unreal/Ningliu.uproject)已启用引擎自带的 Enhanced Input 和 Procedural Mesh Component 插件。PythonScriptPlugin 和 Editor Scripting Utilities 只在编辑器目标中启用。默认图形接口为 DirectX 12。

```powershell
.\tools\ue.ps1 -Task env
.\tools\ue.ps1 -Task build
.\tools\ue.ps1 -Task run
```

`env` 检查引擎位置，`build` 编译 `NingliuEditor Win64 Development`，`run` 通过编辑器的 `-game` 模式启动。要打开工程编辑器，可用 `-Task editor`。工程默认加载引擎的 Entry 地图，开始运行后才会出现校园。

如需离屏试运行编辑器目标，执行 `.\tools\ue.ps1 -Task smoke`。默认的 12 张场景截图保存在 `Unreal/Saved/Review`，可在 `.work/ue-logs/smoke-dev.log` 中查找 `N219 REVIEW COMPLETE 12 captures`。下文的独立版 `Smoke` 检查还会执行玩法验证，另用一组截图。

如果找不到引擎，可把 `NINGLIU_UE_DIR` 环境变量设为含有 `Engine` 子目录的 UE 5.9 根目录，也可在每条命令中传入 `-EngineDir`。脚本优先使用命令行参数，其次读取环境变量，最后查注册表和常见安装位置。编译日志保存在 `.work/ue-logs`。

## 运行独立模拟测试

准备好资源、支持 C++20 的 MSVC x64、Windows SDK 和 Python 3，即可在安装 UE 之前运行下面的 65 组测试。下面的命令优先使用已设置的 `NINGLIU_VCVARS`。如果未设置，就用 Visual Studio 安装程序附带的 `vswhere.exe` 定位工具链。任一测试失败时循环会停止。

```powershell
python -m pip install --target .work\py -r .\tools\requirements-build.txt
if ($LASTEXITCODE -ne 0) { throw '安装河岸测试依赖失败' }
if (!$env:NINGLIU_VCVARS) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (!(Test-Path -LiteralPath $vswhere)) { throw '请将 NINGLIU_VCVARS 设为 vcvars64.bat 的完整路径' }
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw '未找到 MSVC x64 工具链' }
    $env:NINGLIU_VCVARS = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
}
if (!(Test-Path -LiteralPath $env:NINGLIU_VCVARS -PathType Leaf)) { throw '找不到 vcvars64.bat' }

$tests = 'venues','academy','roam','access','sim','fleet','navigation','day','returns','action','court','impact','score','journal','library','lessons','track','response','mingde','speed','feng','sync','campusbus','busui','busdesign','bag','bag_hud','itemart','carry','pose','postures','posture_hud','posture_input','contacts','contacts_map','contact_actions','contact_hud','companions','bus_recovery','room_saves','break','breakcut','break-audio','break-archive','weather','precipitation','weather_observation','observation_map','field_actions','observation_hud','field-sports','transition','field-audio','handbook','ride','waterfront','story','commons','traversal','vault-pose','frames','drivecamera','people','lotus_walk','oufang'
foreach ($test in $tests) {
    & ".\tools\test-$test.cmd"
    if ($LASTEXITCODE -ne 0) { throw "测试失败 $test" }
}
```

配置好工具链后可单独运行任一组。`.\tools\test-navigation.cmd` 会依次运行寻路和班车测试，`pose`、`carry`、`ride` 和 `vault-pose` 会从 `Unreal/Content/Campus/assets` 下的两套人物模型提取骨骼、网格和蒙皮信息。`waterfront` 和 `frames` 使用上述几何库检查河岸、宿舍连廊、立面和拍照视线。`lotus_walk` 和 `oufang` 补测两岸的栈道、室外楼梯、两座新开放教学楼及室内设施。`drivecamera` 与 `people` 分别覆盖跟车镜头和车辆与行人的连续接触。临时编译产物放在 `.work` 下。

## 打包和检查 Windows 版

完成编辑器目标编译后，执行以下命令。`package` 包含烘焙步骤，单独烘焙可用 `-Task cook`。两种任务开始前都会执行 `prepare-source.ps1 -CheckOnly`。若副本与源文件不同，先重新同步。

```powershell
.\tools\ue.ps1 -Task package -Tag v120 -SeparateArchive
```

打包成功后，在 `N219 ARCHIVE` 输出的目录中打开 `Windows\Ningliu.exe`。这是独立的 Win64 Development 版本。请保留完整的 `Windows` 目录。`-SeparateArchive` 每次在 `artifacts/rebuilds` 下创建新目录，方便保留旧版本及其存档。

以下命令选取最近生成的 `v120` 包，离屏运行内置检查并核对 12 张截图。请在打包成功后执行。

```powershell
$archive = Get-ChildItem -LiteralPath .\artifacts\rebuilds -Directory -Filter 'v120-*' |
    Sort-Object Name -Descending | Select-Object -First 1
if (!$archive) { throw '找不到 v120 打包目录，请核对 N219 ARCHIVE 输出' }
$game = Join-Path $archive.FullName 'Windows'
.\tools\review.ps1 -Directory $game -Suite Smoke
```

通过时终端会显示 `N219 VERIFY DONE` 摘要、`0 errors` 和 `Verified 12 images`，最后给出截图目录。脚本要求至少 3,600 项检查和 156,500 个模拟帧。这些数字是检查门槛，实际计数以本次日志为准。把 `-Suite Smoke` 换为 `-Suite Frames` 可复查 36 个取景点、楼外步道、楼层图和两间新教室的课程界面，换成 `-Suite Driving` 可复查车辆接触、落地和起身。查看画面细节、运行其他专项检查或重建模型与地图，请参考[开发指南](Development.md)。
