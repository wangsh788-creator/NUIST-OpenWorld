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

准备好资源、支持 C++20 的 MSVC x64、Windows SDK 和 Python 3，即可在安装 UE 之前运行下面的 67 组测试。[编译环境脚本](../tools/compiler-env.cmd)优先使用 `NINGLIU_VCVARS` 指定的 `vcvars64.bat`，也能通过 `vswhere.exe` 查找本机的工具链。[测试入口](../tools/test-native.ps1)按固定顺序运行，遇到失败时会停在对应的脚本。

```powershell
python -m pip install --target .work\py -r .\tools\requirements-build.txt
if ($LASTEXITCODE -ne 0) { throw '安装河岸测试依赖失败' }
.\tools\test-native.ps1
```

改动追捕逻辑时也可以只跑 `.\tools\test-native.ps1 -Suite action,response`。改动路线文件格式后，另跑 `python -B tools/test_navigation.py` 检查 `NL13` 的二进制布局和障碍物顺序。

配置好工具链后可单独运行任一组。`.\tools\test-navigation.cmd` 会依次运行寻路和班车测试，`pose`、`carry`、`ride` 和 `vault-pose` 会从 `Unreal/Content/Campus/assets` 下的两套人物模型提取骨骼、网格和蒙皮信息。`waterfront` 和 `frames` 使用上述几何库检查河岸、宿舍连廊、立面和拍照视线。`lotus_walk` 和 `oufang` 补测两岸的栈道、室外楼梯、两座新开放教学楼及室内设施。`drivecamera` 与 `people` 分别覆盖跟车镜头和车辆与行人的连续接触。临时编译产物放在 `.work` 下。

## 打包和检查 Windows 版

完成编辑器目标编译后，执行以下命令。`package` 包含烘焙步骤，单独烘焙可用 `-Task cook`。两种任务开始前都会执行 `prepare-source.ps1 -CheckOnly`。若副本与源文件不同，先重新同步。

```powershell
.\tools\ue.ps1 -Task package -Tag v140 -SeparateArchive
```

打包成功后，在 `N219 ARCHIVE` 输出的目录中打开 `Windows\Ningliu.exe`。这是独立的 Win64 Development 版本。请保留完整的 `Windows` 目录。`-SeparateArchive` 每次在 `artifacts/rebuilds` 下创建新目录，方便保留旧版本及其存档。

以下命令选取最近生成的 `v140` 包，离屏运行内置检查并核对 12 张截图。请在打包成功后执行。

```powershell
$archive = Get-ChildItem -LiteralPath .\artifacts\rebuilds -Directory -Filter 'v140-*' |
    Sort-Object Name -Descending | Select-Object -First 1
if (!$archive) { throw '找不到 v140 打包目录，请核对 N219 ARCHIVE 输出' }
$game = Join-Path $archive.FullName 'Windows'
.\tools\review.ps1 -Directory $game -Suite Smoke
```

通过时终端会显示 `N219 VERIFY DONE` 摘要、`0 errors` 和 `Verified 12 images`，最后给出截图目录。脚本要求至少 3,600 项检查和 156,500 个模拟帧。这些数字是检查门槛，实际计数以本次日志为准。把 `-Suite Smoke` 换为 `-Suite Frames` 可复查 36 个取景点、楼外步道、楼层图和两间新教室的课程界面，换成 `-Suite Driving` 可复查车辆接触、落地和起身。查看画面细节、运行其他专项检查或重建模型与地图，请参考[开发指南](Development.md)。

## 录制 v1.3.0 游戏演示

用 v1.3.0 源码编译出的独立版复现这一段。手柄、键鼠和桌面不参与录制。游戏在固定时间步长下回放预设输入，直接写入 2160 张 1080p 画面和引擎混音。实机里保留角色、准星、浮靶与装备读数。建议预留 10 GB 空间，确保 Python 3 和带 libx264、AAC 的 FFmpeg 可用。

```powershell
.\tools\review.ps1 -Directory $game -Suite Arcade
.\tools\kit-record.ps1 -GameDir $game -Tag take01
.\tools\film-encode.ps1 -Take take01 -Kit
```

每次换一个拍摄编号。原始帧和音轨在 `.work/kitfilm-take01` 下，导出文件为 `Review/Ningliu219-v1.3.0-Gameplay.mp4`。已有成片需自行改名保留。检查脚本会对照发射、命中和坍塌日志核对声音，再逐帧解码成片，检查画幅、帧数、时长、声音与七个章节。

## 录制 v1.3.1 全玩法演示

用 v1.3.1 独立版和该标签的录制工具。七组镜头使用游戏内的预设起点和操作，每秒取 30 帧，同时记录游戏原声。录制在后台运行，独立于玩家的旅程。建议预留 25 GB 磁盘空间，准备 Python 3.10 或更新版本、NumPy、SciPy、微软雅黑，以及支持 libass、libx264 和 AAC 的 FFmpeg。

```powershell
.\tools\tour-record.ps1 -GameDir $game -Tag tour01
python -B tools/tour_encode.py tour01 --ffmpeg ffmpeg.exe
```

原始文件在 `.work/tour-tour01-1` 到 `.work/tour-tour01-7`。录制中断后可指定缺少的组，例如 `-Reel 3,4`。已有的组不会被覆盖。剪辑脚本按 [镜头表](../Unreal/Source/Ningliu/Film/Tour.h) 读取 58 段画面，门岗的三个镜头合成等宽三分屏，其他镜头顺序剪辑。[配乐](../Music/CampusTour/score.py) 由程序合成。导出文件为 `.work/tour-edit-tour01/Ningliu219-v1.3.1-Gameplay.mp4`。加 `--verify` 可单独执行音画检查，包括逐帧解码、章节、响度和峰值。

## 录制 v1.4.0 我的学期

沿用上面的 Python 和 FFmpeg 依赖。先按前文取得 `$game`，这次只录第七、八组。建议在同一个 NTFS 分区保留 10 GB 以上空间。剪辑脚本在 `.work` 里用硬链接排列原始帧，游戏包里不会增加素材。游戏包的压缩、解压和游玩不需要这些依赖。

```powershell
.\tools\review.ps1 -Directory $game -Suite Semester
.\tools\review.ps1 -Directory $game -Suite Arcade
.\tools\tour-record.ps1 -GameDir $game -Tag term01 -Reel 7,8
python -B tools/semester_encode.py term01 --ffmpeg ffmpeg.exe --out .work/term01.mp4
python -B tools/semester_encode.py term01 --ffmpeg ffmpeg.exe --out .work/term01.mp4 --verify
```

[学期镜头](../Unreal/Source/Ningliu/Film/TourSemester.inl)用独立的场景起点跳过长距离移动和周次等待，选课、交易、答题走游戏原有操作。[装备镜头](../Unreal/Source/Ningliu/Film/TourRange.inl)使用实际碰撞判定。成片剪接了多个游戏时刻，包括一份示例成绩单。[剪辑脚本](../tools/semester_encode.py)保留游戏声，叠加[原创配乐](../Music/Semester/score.py)、按键与章节标记，导出 60 秒 1080p30 立体声 MP4。重复拍摄请换编号。只跑验证时不要求保留帧文件。
