# 《宁六路 219 号》开发指南

第一次运行请看[源码构建与测试](SourceBuild.md)。本页说明本项目的代码入口、资源生成流程和实机检查方法。所有命令都从仓库根目录执行。

## 校园怎样加载

[工程配置](../Unreal/Config/DefaultEngine.ini)把默认地图设为 `/Engine/Maps/Entry`。[NingliuMode.cpp](../Unreal/Source/Ningliu/NingliuMode.cpp) 在 `BeginPlay` 中加载校园，再创建车辆、列车、行人和导航系统。修改场景时，可以从两类数据入手。

- **可见模型**由 [geometry.py](../tools/geometry.py) 写入 `N219` 格式的 `.bin` 文件，[CampusAssets.cpp](../Unreal/Source/Ningliu/CampusAssets.cpp) 读取网格、材质分组和实例。场景坐标 `(x, y, z)` 依次表示东、上、南，单位为米。换到 UE 后为 `(-z, x, y) × 100` 厘米。
- **通行和碰撞**由 [navigation.py](../tools/navigation.py) 从 `campus.json` 和 `transit.json` 提取，写入 `NL13` 格式的 `routes.dat`。[City.cpp](../Unreal/Source/Ningliu/City.cpp) 加载道路、障碍、站台和下穿通道。校界还用到源码中的边界点，移动围栏或门岗时要一并检查。

[打包设置](../Unreal/Config/DefaultGame.ini)会烘焙 `/Game/Runtime` 下的材质和音频，并以独立文件形式复制 `Content/Campus`。游戏运行时从这两个位置读取资源。资源改动需要重新打包才能在独立版中生效。

## 按功能找代码和测试

下表列出 [Unreal/Source/Ningliu](../Unreal/Source/Ningliu/) 中的主要文件。独立测试的入口为 `tools/test-名称.cmd`，用于检查模拟逻辑。画面和界面由打包后的实机测试覆盖。

| 功能 | 主要文件 | 独立测试 |
| --- | --- | --- |
| 地面、游泳、台阶、下穿通道 | `City.cpp`、`Movement.cpp`、`TunnelProfile.inl` | `sim`、`venues` |
| 地图、寻路、行人和校内小公交 | `Pathfinder.cpp`、`CampusLife.cpp`、`HUD/MapHUD.cpp` | `navigation`、`day` |
| 校门、车位和地铁闸机 | `CampusAccess.cpp`、`CampusAccess.inl`、`AccessParking.inl`、`MetroAccess.inl` | `access` |
| 共享车调度、取车和返校 | `BikeFleet.cpp`、`CampusCycling.cpp`、`ReturnTrip.inl` | `fleet`、`returns` |
| 教学楼、教室和座位 | `TeachingPlan.cpp`、`TeachingScene.cpp`、`CampusTeaching.cpp` | `academy` |
| 自由漫游和飞行 | `FreeTravel.h`、`CampusFreedom.cpp` | `roam` |
| 步行和车辆碰撞反馈 | `Impact.inl`、`ImpactView.cpp` | `impact` |
| 人物互动、练习和篮球 | `CampusAction.cpp`、`CampusConflict.cpp`、`CampusResponse.cpp`、`CourtPlay.cpp`、`CampusBasketball.cpp` | `action`、`court`、`score`、`response` |
| 风云赛场、主田径场 | `FengCourt.h`、`TrackTrial.h` | `feng`、`track` |
| 图书馆、明德楼、课堂、手记 | `CampusTeaching.cpp`、`TeachingPlan.cpp`、`CampusJournal.cpp` | `library`、`mingde`、`lessons`、`journal`、`room_saves` |
| 动作与人像 | `PostureState.h`、`AvatarPose.inl`、`PostureMenu.h`、`Input/PosturePlayKeys.inl` | `postures`、`pose`、`posture_hud`、`posture_input` |
| 物品栏和外观 | `CampusBag.h`、`HUD/BagHUD.inl`、`CampusItemDesign.h`、`CampusCarry.inl` | `bag`、`bag_hud`、`itemart`、`carry` |
| E1 乘车、站点、线路 | `CampusBus.h`、`CampusBusUI.h`、`Input/BusAction.inl`、`HUD/BusMapHUD.inl` | `campusbus`、`busui`、`busdesign`、`bus_recovery` |
| 昼夜、天气、降雨和异步天空切换 | `CampusClimate.inl`、`SkyTransition.inl` | `weather`、`precipitation`、`transition` |
| 六站巡测和读数笔记 | `WeatherObservation.h`、`ObservationSession.h`、`Input/FieldKeys.inl` | `weather_observation`、`observation_map`、`observation_hud` |
| 足球、百米和球场声音 | `FieldSports.cpp`、`FieldSports.inl`、`FieldAudio.h` | `field_actions`、`field-sports`、`field-audio` |
| 倒树、玻璃、墙体和校园报修 | `BreakState.inl`、`BreakGeometry.inl`、`BreakCut.h`、`CampusDamage.cpp`、`BreakVisual.cpp`、`BreakAudio.h`、`BreakArchive.h` | `break`、`breakcut`、`break-audio`、`break-archive` |
| 室友邀约、纪念物、好友合拍 | `CampusContacts.h`、`ContactSession.h`、`Save/JourneyContacts.inl`、`CampusPortrait.h` | `contacts`、`contacts_map`、`contact_actions`、`contact_hud`、`companions` |
| 采访、校对、结局与照片排版 | `CampusStory.h`、`CampusStory.cpp`、`HUD/StoryHUD.inl`、`CampusAlbum.cpp` | `story` |
| 食堂、寝室、公共自习区 | `CommonsSites.inl`、`TeachingPlan.h`、`HUD/CommonsHUD.inl` | `commons` |
| 过障、攀爬、骑行时的手脚 | `TraversalState.inl`、`VaultPose.h`、`Movement.cpp` | `traversal`、`vault-pose`、`ride` |
| 桥栏、驳岸和停车落脚 | `Movement.cpp`、`City.cpp` | `waterfront` |
| 随场景切换的按键帮助 | `Verification/Views/HandbookShots.inl`、`Verification/HandbookValidation.inl` | `handbook` |
| 行驶速度、脚步与提示音 | `CampusAudio.cpp`、`SoundClock.h`、`Verification/CampusAudioProbe.cpp` | `speed`、`sync` |

### 改一次操作，要看哪几处

用「命中路人之后会发生什么」来走一遍。

1. [输入](../Unreal/Source/Ningliu/Input/CampusInput.cpp)读取本帧按键。`FrameInput.h` 把按下、按住和方向轴区分开。`MenuKeys.cpp` 处理菜单，`PlayKeys.cpp` 处理移动和交互，`PhotoControls.cpp` 处理拍照。按钮和快捷键共用 [CampusCommands.h](../Unreal/Source/Ningliu/Input/CampusCommands.h) 中的操作编号。
2. [每帧更新](../Unreal/Source/Ningliu/CampusTick.cpp)先结算移动，再交给 `AdvanceResponse` 判断距离，最后处理这一帧新发生的接触。因此出警倒计时从命中的下一帧开始。要调到场时间、脱身距离或拦停条件，看 [CampusResponse.cpp](../Unreal/Source/Ningliu/CampusResponse.cpp) 和对应的头文件。运行 `.\tools\test-native.ps1 -Suite action,response` 检查边界。
3. [主线](../Unreal/Source/Ningliu/CampusJourney.cpp)更新目的地，`CampusHints.cpp` 决定显示哪句提示。`CampusView.cpp` 更新人物和车，`CampusCamera.cpp` 更新镜头，`CampusAudio.cpp` 更新声音。`HUD/CampusHUD.cpp` 选择当前页面，追捕提示在 `HUD/ActionHUD.inl`，页面共用 `HUD/CampusHUDFrame.h` 的画布和点击区域。
4. [存档槽](../Unreal/Source/Ningliu/Save/CampusSave.cpp)按 `Arrival.json`、`LastGood.json`、`BeforeSandbox.json`、`PreviousJourney.json` 的顺序尝试恢复。`JourneyWrite.cpp` 写字段，`JourneyRead.cpp` 校验整份候选存档，通过后才替换当前世界。`JourneyPursuit.inl` 负责恢复追捕。自由漫游期间的进度不会写回主线。备份时同时保留 `Saved/SaveGames` 和 `Saved/Photos`。

打包后运行 `.\tools\review.ps1 -Directory $game -Suite Response`，按顺序看 `strikearrive`、`pursuit` 和 `pursuitescape`。实机断言在 [Verification](../Unreal/Source/Ningliu/Verification/)，截图场景在 `Verification/Views`。这部分会编入 Windows 开发版，保持目录名与打包规则一致。

### 保持代码和存档兼容

- C++ 沿用仓库根目录的 [clang-format 配置](../.clang-format)。UE 头文件依赖包含顺序，`.generated.h` 保持在最后。给按键加动作时先查已有编号，避免让界面和回放使用不同的值。
- Python 按 [Ruff 配置](../ruff.toml)格式化改过的文件。修改 `navigation.py` 后先运行 `python -B tools/test_navigation.py`。`NL13` 障碍物的顺序会影响旧存档中的下标，追加新物件时保留已有顺序。

## 重建场景与模型

改动模型、地图或标牌时才需要以下步骤。生成脚本会改写仓库中的资源，建议先在单独的工作副本验证。示例使用 Python 3.13、Node.js 24、Microsoft Edge 和 Windows 字体。地铁站文字会从 `C:\Windows\Fonts` 读取微软雅黑粗体和 Arial 粗体。南气园旧校名使用华文新魏（`STXINWEI.TTF`），缺少该字体时改用楷体（`simkai.ttf`）。首次安装依赖需要联网。

```powershell
.\tools\prepare-source.ps1 -MapSources
py -3.13 -m venv .work\build-env
$py = (Resolve-Path .\.work\build-env\Scripts\python.exe).Path
& $py -m pip install -r .\tools\requirements-build.txt
npm.cmd install --prefix .\.work\tools --no-save --no-package-lock playwright-core@1.66.0
$env:PYTHONUTF8 = '1'
```

`-MapSources` 将[三份 OSM 摘录](../data/osm/)复制到 `.work/refs`，供 [source_map.py](../tools/source_map.py) 读取。如果同名文件内容不同，脚本会保留原件并停止。请先备份并移走自己的摘录，再重试。

[模型目录](../Models/)包含建模脚本和 22 份已导出的 JSON。改动脚本后，先运行对应的导出程序。例如 `& $py Models/Avatar/build.py` 会重建两个人物。地铁车厢用 `Models/Metro/build.py`，电动车、轿车和小公交分别用 `Models/Vehicles` 下的 `ebike.py`、`greenhouse.py` 和 `shuttle.py`。16 个地标模型按 [Landmarks](../Models/Landmarks/) 中的对应脚本导出。其中 `gate.py` 生成 `east_gate.json`，`yifu.py` 一次生成逸夫楼和三组学院建筑。部分字牌还会用到华文行楷、楷体或 Consolas。

外立面来自[随库保存的 11 张 CC0 材质](../Models/Surfaces/README.md)。[逐楼清单](coverage.csv)记录建筑名、模型及外墙分配，[补拍说明](Facades.md)区分实拍参考和推定部分。重建共用教室图集可运行 `& $py tools/study_atlas.py`。修改 `CommonsSites.inl` 中的楼名后请再运行 `& $py tools/commons_atlas.py`。气象楼北面的灯带在 `TowerLamps.inl` 中按太阳高度更新。

复现 v1.2.2 发布版时，请保留仓库里的 `Play/assets/transit.bin`，运行 [prepare-source.ps1](../tools/prepare-source.ps1) 即可。重新生成地铁模型会使用[后来调整的站房外墙和招牌](../tools/metro_front.py)，信息工程大学站会多出 6,800 个三角面。两版的站台、出入口和通行数据相同。

以下命令读取模型 JSON，生成校园、地铁、地图和标牌，并检查道路与车站。请保留 `build.py` 后面的参数，以便沿用仓库内已有的纹理和影像。

```powershell
& $py tools/build.py models campus transit
& $py tools/cartography.py
& $py tools/stage.py
& $py tools/check_streets.py
& $py tools/metro_check.py
.\tools\prepare-source.ps1 -CheckOnly -MapSources
```

[stage.py](../tools/stage.py) 生成导航数据和标牌，再调用资源准备脚本同步到 UE。只改两个 JSON 中的碰撞数据时，可单独执行 `& $py tools/navigation.py` 和 `.\tools\prepare-source.ps1`。如果道路形状也有变化，须同步更新地图和场景网格。

### 检查地标通行

同步资源后，可运行以下三条命令，依次检查网格和楼梯、步行通行、老校门车辆通行。后两项使用 `Unreal/Content/Campus/assets/routes.dat` 和游戏的 C++ 模拟代码。

```powershell
& $py .\Models\Landmarks\verify_sites.py
& .\Models\Landmarks\test-play.cmd $py
& $py .\Models\Landmarks\verify_sites.py --drive-gate
```

这些地标测试优先沿用当前 x64 开发者命令行的 `cl.exe`。若找不到编译器，则依次检查 `NINGLIU_VCVARS`、`vswhere.exe` 和 Visual Studio 18 Build Tools 的默认安装位置。也可按[构建指南](SourceBuild.md#运行独立模拟测试)手动指定 `vcvars64.bat`。临时编译产物位于 `Models/Landmarks/review`。

## 更新音频和材质

沿用上一步的 Python 环境。运行 `& $py tools/audio_build.py --check` 可用[音频脚本](../tools/audio_build.py)检查现有 WAV 和混音。重建五段地铁播报需要 Windows 本地语音 `Microsoft Huihui Desktop`。只更新篮球落地声时，可运行 `& $py tools/audio_build.py bounce`。

改动 WAV 或 [UE 材质脚本](../tools/ue_materials.py) 后，先确认编辑器目标已编译，再执行以下命令。它会重建 7 个材质，并将 `Play/sound` 中列入清单的 34 个 WAV 重新导入为 UE 音频包。其他录音不会导入。增加音效时请同时更新 [prepare-source.ps1](../tools/prepare-source.ps1) 和材质脚本中的音频清单。提交前检查生成的 `.uasset` 和对应的源文件。

```powershell
.\tools\prepare-source.ps1
.\tools\ue.ps1 -Task materials
.\tools\prepare-source.ps1 -CheckOnly
```

## 检查打包后的游戏

沿用[构建指南](SourceBuild.md)中的 `$game`，或将它设为 `artifacts` 下包含 `Ningliu.exe` 的 Windows 目录。[review.ps1](../tools/review.ps1) 默认使用 `artifacts/Windows`，新一轮检查会自动生成独立编号。

```powershell
.\tools\review.ps1 -Directory $game -Suite Activities
.\tools\review.ps1 -Directory $game -Suite Impacts
```

| `-Suite` | 检查内容 |
| --- | --- |
| `Smoke`、`Full` | 快速检查或主线、交通、天气、相册等更多画面 |
| `Access`、`Posts` | 闸机、校门、岗点和停车位 |
| `Academy`、`Roam` | 教室、楼梯、电梯、飞行和骑行 |
| `Architecture`、`Passages` | 气象谷、体育馆和下穿通道 |
| `Activities`、`Impacts` | 人物互动、篮球，以及步行和车辆碰撞 |
| `Journal`、`Wayfinding` | 校园手记、地图、导航与还车 |
| `Library`、`Mingde`、`Lessons` | 图书馆、南北连廊、观察课 |
| `Feng`、`Oval`、`Response` | 风云赛场、主田径场及冲突响应 |
| `Postures`、`Carry`、`Circulator` | 俯卧、蹲行、日常动作、人像、物品外观与环线乘车 |
| `Story` | 两条采访线、跨章节读档、片尾、实际合影排版和相册重新打开 |
| `Commons`、`Handbook` | 放大地图选宿舍、食堂和公共区、不同场景的 F1 帮助 |
| `Traversal` | 闸机、桌椅、围栏、临水落点及两种视角的扶握 |
| `Skies`、`Weather`、`Soccer` | 不同时刻与天气、六站巡测、球场和百米 |
| `Breaks` | 实景碰撞、碎片、树冠落地、穿过缺口、主线保存、报修与复原 |
| `Contacts` | 邀约、东西看台步行交付、六件纪念物、好友合拍写入和重开 |
| `Film` | 以 1920×1080、每秒 30 帧录制 150 秒，共 4,500 帧 |

除 `Film` 外，各组都会执行 [CampusValidation.cpp](../Unreal/Source/Ningliu/Verification/CampusValidation.cpp) 中的内置检查，再按 [CampusReview.cpp](../Unreal/Source/Ningliu/Verification/Views/CampusReview.cpp) 的场景截图。`Full` 有自己的截图清单，专项画面可按表单独运行。脚本会检查日志、截图数量和文件大小。画面细节可打开截图查看。

检查使用隔离的存档和照片目录。日志位于 `.work/ue-logs/native-编号.log`，截图位于 `Review/Native-编号`。复核已有结果时，指定相同的 `-Take`、`-Suite` 和游戏目录，再加上 `-Inspect`。

### 离线复核音画同步

装好 NumPy 和 SciPy 后，可对编译好的编辑器版执行以下命令。录制使用 UE 的离线渲染器和 30 帧固定时钟，无需打开麦克风，也不会更改系统音量。

```powershell
.\tools\ue.ps1 -Task audio -Tag timing
python .\tools\check_audio.py timing
.\tools\test-sync.cmd
.\tools\test-speed.cmd
```

检查脚本对齐 48 kHz 混音和声音素材，核对快门、脚步、语音、暂停后续播、车门、入网及触地事件。树木、玻璃、砌体和金属的参考信号由游戏现场合成，脚本还会核对树冠落地的第二次声响。结果只反映事件进入引擎混音的时间差。耳机连接、操作系统处理和显示延迟仍会影响实际体验。另两组测试分别验证不同帧率下的步态与投篮、实际行程与仪表的比例。

### 录制撞击与修复

每帧按 1/30 秒推进游戏，并同时记录引擎的离线混音。相机跟随接触位置，玻璃和墙体分别取自体育馆和校园外墙。完整运行后会检查落树、破口、连续碰撞和报修，输出 16 秒的 `Review/Impacts.mp4`。

```powershell
$take = 'impact-' + (Get-Date -Format 'yyyyMMdd-HHmmss')
.\tools\ue.ps1 -Task build -Tag $take
.\tools\ue.ps1 -Task breakfilm -Tag $take
.\tools\film-encode.ps1 -Impact -Take $take
```

### 录制 20 章实机演示

沿用上文的 `$game`，准备 Node.js 和带 libx264、AAC 编码器的 FFmpeg。[编码脚本](../tools/film-encode.ps1)优先使用 `PATH` 中的 `ffmpeg.exe`，也能使用已安装到 `.work/py/imageio_ffmpeg/binaries` 的本机版本。录制前请留出保存 4,500 张 PNG 和视频的空间。脚本会覆盖 `Review/Ningliu219.mp4`，如需保留上一次成片，请先另存。

```powershell
$take = 'film-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
.\tools\review.ps1 -Directory $game -Suite Film -Take $take
.\tools\film-encode.ps1 -Take $take
```

[CampusFilm.cpp](../Unreal/Source/Ningliu/Film/CampusFilm.cpp) 按固定步长录制画面，将帧序列保存到 `.work/frames-编号`。150 秒是成片时长，实际录制耗时取决于机器性能。[film-audio.cjs](../tools/film-audio.cjs) 使用游戏已有音效混音并写入 20 个章节。编码完成后，脚本会解码核对帧数、时长、章节和 48 kHz 立体声音轨，再把成片复制到 `Review` 并校验 SHA-256。重新编码时，保留帧目录和对应的 `.work/ue-logs/native-编号.log`，沿用原来的 `$take` 执行最后一条命令。

[碰撞音效](../tools/film-contact.ps1)使用日志里实际撞树的那一帧。当前版本在第 2,233 帧，早期演示在第 2,241 帧。改过路线或碰撞体后，如果检查报出新的帧号，先回看 `impacttree1` 镜头，确认接触和音效同步再更新预期值。旧素材缺少日志时，混音脚本会提示并保留早期演示的时间点。

## 校园取景与驾驶回归

[取景清单](../tools/review-shots.psd1)按测试组列出镜头，数组顺序就是实机拍摄顺序。要加一个镜头，先在 `Verification/Views` 里定义机位，再把名字放进对应的数组。`Film` 通过 `title` 启动，连续录制的分镜由 `Film/CampusFilm.cpp` 控制。

需要重新检查同一轮截图时，沿用保存时的组名和 `-Take` 编号，加上 `-Inspect`。它会读取 `.work/ue-logs` 里的日志和 `Review/Native-编号` 里的图像，可以在游戏关闭后执行。

- 运行 `tools/review.ps1 -Directory $game -Suite Frames`，检查三页选择面板、36 个机位、九个室内入口、两门选修课、补充路口、地图落点与相册。[机位表](../Unreal/Source/Ningliu/CampusFrames.h)记录视角、天气与时间。
- 运行 `tools/review.ps1 -Directory $game -Suite Driving`，检查起飞、抛物线顶点、着地、起身、慢速擦碰和骑手，再检查车辆、地道和相册，共 12 张画面。驾驶测试脚本只在隔离的测试会话下运行。
- 日志的 `N219 CHASE` 行对比 30、60、90、144 Hz 下的普通行驶和加速行驶。`control` 是旧跟车算法达到跳变条件的次数，`jumps` 是现在的次数。这项检查测量视角位移的连续性。实际 GPU 渲染帧时间还取决于设备和设置。
- 校园网格在每个静态批次内复用完全相同的顶点，位置、法线、UV 和颜色中的任一项不同就分开保存。窗灯按四边形编号更新，所以单独保留窗户的顶点布局。原始网格超过 GitHub 单文件上限，改用 [Gzip 与两级哈希校验](../tools/terrain_source.py)。重新生成校园时一并更新 `Play/assets/terrain.bin.gz` 和 `Play/assets/terrain.source.json`。本地同目录的 `terrain.bin` 留给 UE 和测试工具读取。

## 发布前

保留[原创代码许可](../LICENSE)、[影像使用说明](Aerials.md)和[素材署名](Assets.txt)。地图数据来自 [© OpenStreetMap contributors](https://www.openstreetmap.org/copyright)，采用 [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/)。系统字体、引擎和本地工具链由开发者自行安装。提交时请排除 `Saved`、`.work`、生成的游戏包、测试截图、个人路径和原始照片。

### 生成版本包

在 PowerShell 7 下，在 `$game` 指向刚打包的 `Windows` 文件夹时，运行以下命令。需要 Node.js。`verify-package.cjs` 核对可执行文件、131 个项目资源、引擎文件清单与使用说明，再把本次哈希写入 `.work/Windows.stage.sha256`。`pack-native.ps1` 只打包这 175 个文件，排除存档、个人照片和日志，压缩后逐项解码核验。当前发布的 Windows 游戏包另有[逐文件 SHA-256](Win64.sha256)，本地重新编译的文件可能因工具链和打包时间不同而有所变化。

```powershell
node .\tools\verify-package.cjs --stage "--candidate=$game"
if ($LASTEXITCODE) { throw '游戏包资源核验失败' }
.\tools\pack-native.ps1 -Directory $game -UseStagedHashes -Tag localcheck
.\tools\pack-native.ps1 -Directory $game -UseStagedHashes -Tag localcheck -CheckOnly
```

### 查看导览

[导览页](../Review/index.html)的 152 张实机图片在 `Review/gallery`。打开页面后可按分类浏览。视频文件单独放在 [v0.2.0 的发行页](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.2.0)，下载 MP4 后用页面上的文件选择框打开，或改名为 `Ningliu219.mp4` 放到 `Review` 下。导览只播放实机画面，游戏本体运行于 Windows。

`node tools/gallery.cjs` 可核对图集名称和尺寸。重建时先移出既有的 `Review/gallery`，再运行下面的命令。请选用没用过的后缀。转码需要带 libwebp 的 FFmpeg。`check-guide.cjs` 需要同目录 MP4、Edge 与前面安装的 Playwright Core。

```powershell
$suffix = 'demo'
foreach ($suite in 'Full','Access','Roam','Architecture','Passages','Academy','Activities','Impacts') {
    $stem = if ($suite -eq 'Full') { 'final' } else { $suite.ToLowerInvariant() }
    .\tools\review.ps1 -Directory $game -Suite $suite -Take "$stem$suffix"
}
node .\tools\gallery.cjs $suffix
node .\tools\check-guide.cjs
```

## v1.0 验证记录

[临水存档迁移](Waterfront-v1.md)列出从 v0.9 升级时的行人和载具抽样方法。用 `tools/test-waterfront.cmd` 可在本机运行当前地图的回归测试。

[《云隙初见》配乐工程](../Music/Cloudbreak/README.md)可以重建 90 秒成曲、纯伴奏和四个乐器分轨。

### 检查 90 秒实机预告片的原声

在仓库根目录操作。先在 Windows 上用编译好的编辑器版录制。`-NingProof` 只抽取部分画面，完整保留 30 帧每秒的游戏过程和 48 kHz 混音。

```powershell
./tools/ue.ps1 -Task trailer -Tag sample -Extra '-NingProof'
```

装好 NumPy 和 SciPy 后，Windows、macOS 和 Linux 均可运行[检查脚本](../tools/check_trailer.py)。换机器时，把原始 `mix.wav` 放到目标仓库的 `.work/trailer-sample/`。若有 `.work/ue-logs/trailer-sample.log`，脚本还会核对两次撞击的帧号。系统使用 `python3` 时请替换命令名。

```sh
python tools/check_trailer.py .work/trailer-sample
```

共检查 12 个声音事件，包括刷码、开闸、合影快门、百米发令、踢球、足球入网、运球、投篮命中、篮球落地、撞树、树冠落地和玻璃碎裂。每项时间偏差须在 ±16 毫秒内，相关系数至少为 0.20。

可在 Python 中将声音推迟一帧复验。开头补 1,600 个静音采样，末尾移除等长音频。预期各项显示 `FAIL`，最后抛出 `ValueError`。原文件保持不变。

```python
import numpy as np
from tools import check_trailer as t

_, raw = t.read_pcm(".work/trailer-sample/mix.wav")
late = np.pad(t.mono(raw)[:-t.FRAME], (t.FRAME, 0))
t.verify(late, t.references(t.sounds(), False))
```

检查范围限于本版时间线和引擎混音，无法判断成片剪辑或播放设备引入的延迟。
