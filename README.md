# 宁六路 219 号

**南京信息工程大学校园开放世界**　·　Windows x64　·　Unreal Engine 5.9　·　中文单机

[**下载最新游戏**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/latest)　·　[全部版本](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases)　·　[按键说明](docs/Native.txt)　·　[编译游戏](docs/SourceBuild.md)　·　[校园影像集](docs/Aerials.md)

<details>
<summary><strong>English Overview · Architecture &amp; Automated Verification Harness</strong></summary>

<br />

**Ningliu Road No. 219 (`NUIST-OpenWorld`)** is a single-player open-world campus simulation for Windows x64 built with **Unreal Engine 5.9 (C++20 / DirectX 12)**, **headless Blender 4.5**, and **Python** procedural geometry pipelines.

- **Multimodal Survey-to-Simulation Pipeline**: Reconstructs **148 surveyed campus structures** (within 820 OpenStreetMap footprints, 542 roads, 12,717 trees, and **332 enterable rooms/classrooms**) from **49 aerial survey frames** (registered via 2D affine control-point fitting; see [`Models/CampusSurvey/README.md`](Models/CampusSurvey/README.md)), street-level reference photos, and OSM vectors. Parametric Python generators export headless Blender 4.5 geometry (`345,175`-triangle GLB) into custom `N219` static mesh batches (`2,163,046` triangles across `579` batches; `291,310` Blender vertices verified 1:1 against runtime meshes; `3,751` dynamic night-lit window quads) and `NL13` navigation/collision binaries (`routes.dat`, `1,923` collision slots).
- **Deterministic Automated Verification Harness** (see [`docs/SourceBuild.md`](docs/SourceBuild.md) & [`docs/Development.md`](docs/Development.md)):
  - **68 standalone C++20 & Python simulation regression suites** (`tools/test-native.ps1`) runnable prior to full engine packaging.
  - **96 bidirectional multi-framerate traversal passes** across 16 routes at 30 / 60 / 120 Hz (**105,270 deterministic checks**).
  - **Asset & package integrity gates**: 0-error / 0-warning glTF/GLB validation, byte-identical procedural rebuild checks, and per-file SHA-256 staging verification across 174–175 packaged files (`tools/verify-package.cjs`).
  - **Headless UE 5.9 runtime & audio-visual verification**: Off-screen gameplay validation (`tools/review.ps1`, **3,600+ assertions over 156,500+ fixed-timestep frames**, 43 paired 1080p before/after camera captures) and offline 48 kHz waveform cross-correlation across 12 physical collision/foley events within **±16 ms** (`r >= 0.20`, `tools/check_trailer.py`).
- **License & Attribution**: Independent personal creation, unaffiliated with the university or operating entities. Original source code is licensed under [MIT](LICENSE); map data © OpenStreetMap contributors ([ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/)).

</details>

[![宁六路 219 号 · 给明天的风，点击下载 60 秒剧情宣传片](Review/FirstIssue/cover.webp)](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.1.0/Ningliu219-v1.1.0-Trailer.mp4)

[**v1.1.0 剧情宣传片 · 60 秒**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.1.0/Ningliu219-v1.1.0-Trailer.mp4)　·　[镜头与配乐](Music/FirstDay/README.md)　·　[十分钟试玩](docs/Walk.md)　·　[补拍清单](docs/Facades.md)　·　[下一版的五个方向](docs/Next.md)

16:32，S8 线的列车开向信息工程大学站。三位室友约你 17:30 在气象楼南广场合影。出站后往西走，可以从东苑南门进校。沿六合大道往北走，能看到九柱门。走错路也没关系，室友会等你。

## v1.5.0 · 见山园与校园球场

[**下载 Windows 游戏包**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.5.0/Ningliu219-v1.5.0-Win64.zip)　·　[安装说明与按键](docs/Native.txt)　·　[文件校验](docs/Win64.sha256)

标题页按 **F5** 进入自由漫游。想逛新楼，可以从大学生活动中心的玻璃门厅出发，沿路去风云剧场，再到西苑穿过阅江楼与揽江楼之间的广场。

沿中苑主田径场走到西看台，背后是见山园。往南能看到游泳馆，向西可到天鹅湖音乐台。[校图对照、楼宇变更和复核方法](Models/CampusSurvey/README.md#主校区逐栋核对)

- 自由漫游按 **M → 运动场地**，点击场地名称直达。也可以步行进场。
- **投篮**　东苑 16 片、西苑 10 片、文园 6 片、风云赛场 8 片，另有东苑体育馆的室内场地。任选一片按 **H**，面朝任一篮筐，按住鼠标左键，等指针进入绿区时松开。
- **踢球**　东苑、中苑、西苑、风云赛场各有一片。走到草坪上按 **H**，左键蓄力射门，右键切换挑射，**E** 选点球或绕杆。中苑跑道和风云百米直道仍可单独计时。
- 再按 **H** 结束练习。场地位置以游戏地图为准，各组球场的分片数属于游戏布局。

## 开始游戏

在发布页下载文件名以 `-Win64.zip` 结尾的游戏包，完整解压到可写目录，双击 `宁六路219号/Ningliu.exe`。请保留旁边的 `Engine` 和 `Ningliu` 文件夹。可以离线游玩，无需安装编辑器。

- **新生报到**　登记后按空格快进地铁，开门按 F 下车。按 J 走到闸机，按 F 刷码。按 M 找气象楼，到了广场先下车，靠近室友按 F，按 Enter 合影。
- **给明天的风**　合影后按 B 读第一封信。选好床铺、和室友吃顿饭，第二天再去听课、查资料、测天气。片尾结束会自动翻开创刊号。按 P 留存整版，看到保存成功后按 Esc 收起，再按 Tab、G 看相册。
- **自由漫游**　标题页或游戏内按 F5 切换。按 Q 选车、换天气或前往地标，按 Z 起飞。漫游不写入主线存档，切回主线即可继续原来的旅程。
- **随时查按键**　按 F1 打开帮助，Tab 打开手机，Y 查看室内导览，K 找电动车。地图从默认比例放大三档后能直接点宿舍楼名，导航到入口。主线可按 F6 保存、F9 读档。换版本前退出游戏，将原游戏的 `Ningliu/Saved` 目录迁到新版本同一位置，里面有存档和你拍的照片。

## v1.4.0 · 我的学期

[**下载 Windows 游戏包**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.4.0/Ningliu219-v1.4.0-Win64.zip)　·　[**一分钟实机演示**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.4.0/Ningliu219-v1.4.0-Gameplay.mp4)　·　[第一节课和第一笔报酬](docs/Semester.md)　·　[录制方法](docs/SourceBuild.md#录制-v140-我的学期)

[![打开我的学期，点击看实机](Review/Semester/termweek.png)](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.4.0/Ningliu219-v1.4.0-Gameplay.mp4)

出了地铁按 **=**，或从 **Tab** 手机打开「我的学期」。去气象楼南广场报个社团，带着 88 元校园卡到红星小屋点餐。下午顺路送一单去图书馆，进门整理四本书，晚上去尚贤楼听「风向与风速」。按 **T** 可以在课表里等到上课，按 **M** 标记楼门。第 17 周交卷后能看到自己的加权绩点。

**自由漫游仍保留全部五种装备。** 户外按 **F5** 切换模式，按 **Q** 打开面板。主键盘 **6** 手枪、**7** 自动步枪、**8** RPG、**9** 坦克、**-** 直升机。左键开火，右键瞄准，**G** 练浮靶，**End** 查看和修复场地。视频从 00:33 起演示武器、命中、坍塌和修复。

## v1.3.1 · 全玩法实机演示

[![三种电动车进校方式，点击下载实机短片](Review/CampusTour/ThreeWays.jpg)](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.1/Ningliu219-v1.3.1-Gameplay.mp4)

[**播放或下载 2 分 16 秒实机短片**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.1/Ningliu219-v1.3.1-Gameplay.mp4)　·　[Windows 游戏包](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.1/Ningliu219-v1.3.1-Win64.zip)　·　[录制和剪辑方法](docs/SourceBuild.md#录制-v131-全玩法演示)

00:22 同步看三种进校方式，01:19 去球场，01:37 看追捕与脱身，01:50 试装备。手枪、步枪、RPG、坦克炮和直升机火箭都能打中人物、建筑、树干、围栏和车辆。击中人物会触发出警，远离追击民警超过 100 米可以脱身。浮靶练习时人物安全。

## v1.3.0 · 自由漫游

[![海燕直升机飞过气象楼，点击下载 72 秒实机演示](Review/FreeKit/Flight.png)](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.0/Ningliu219-v1.3.0-Gameplay.mp4)

[**下载 72 秒实机游玩视频**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.0/Ningliu219-v1.3.0-Gameplay.mp4)　·　[Windows 游戏包](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.3.0/Ningliu219-v1.3.0-Win64.zip)　·　[复现这段录像](docs/SourceBuild.md#录制-v130-游戏演示)

按 **F5** 进入自由漫游，在 **Q** 面板中选择装备。按 **6** 使用手枪，**7** 切换自动步枪，**8** 使用 RPG，**9** 驾驶坦克，**−** 驾驶直升机。左键开火，右键瞄准，R 换弹。面向空地按 **G**，试试 45 秒内能击中多少枚浮靶。

坦克车身与炮塔可分别转动。直升机用空格升空，Ctrl 下降，A / D 侧飞。重型弹药能在不同高度打出缺口，连续命中可以使楼体或一段楼翼倒塌。按 **F** 下车，离开损坏范围，按 **End** 查看并确认修复。切回旅程时保留原有存档。

## v1.2.2 · 追捕

击中他人后，屏幕会显示 15 秒出警倒计时。民警赶往事发地点，到了再追你。站在原地会被抓，跑开后也能骑车或开车。看的是**你和民警之间的距离**，超过 100 米就能脱身，正好 100 米仍会被追。

连续命中不会重置倒计时。只有在主线中被抓才会留下处理记录，存档会保留倒计时和追击进度。自由漫游下同样可以体验追捕，体育馆陪练不触发出警。

## v1.2.1 · 明德楼东侧的红星小屋

[**下载 Windows v1.2.1**](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.2.1/Ningliu219-v1.2.1-Win64.zip)　·　[新旧位置对照](docs/MingdeShop.svg)　·　[核对依据](docs/Facades.md)　·　[校方明德楼全景](https://map.nuist.edu.cn/qj/nxd34/index.html)

站在主路上，面对明德楼正门往右看。沿着南翼走到外楼梯旁，就能看到德克士小屋的红星和两把蓝伞。这里在尚贤楼东北侧，过斑马线就到往昔园。旧址已恢复为步道。

自由漫游中按 **M**，放大明德楼东侧，点「德克士」标记店门，再按 **Enter** 直接到门外。也可以从南气园沿主路向西走。v1.4.0 中可以下车走到店前按 **=** 点餐或取件。

![明德楼东侧实机画面，白墙红星、三段店招和路边的蓝伞](Review/EastCampus/mingde-shop.webp)

## v1.2.0 · 从文达桥到藕舫园

[下载 Windows v1.2.0](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.2.0/Ningliu219-v1.2.0-Win64.zip)　·　[看实机图，沿路找门](docs/EastCampus.md)　·　[课堂玩法](docs/Lessons.md)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v1.2.0)

**从长望楼开始走一趟。** 按 **F5 → Q → P**，用 Tab 翻到「中苑与西苑」，按 **6** 看正门。按 Esc 放下相机，穿过门廊，在《师说》石碑前按 F。沿任一侧楼梯上二楼，从信息中心进门，向左找 202。选空位按 F 坐下，按 O 把七个时刻的气温连成曲线。

![长望楼的金字、拱顶与通向信息中心的双梯](Review/EastCampus/entrance.webp)

- **池边的两座桥**　从「中苑与西苑」的 1 号机位沿池岸走。折桥尽头是水亭，绕到北面的直桥才能过池去藕舫楼。沿途还可以看长望塔、北辰楼、范仲淹像和校名花坛。
- **文达桥到东苑**　在「东苑与文达桥」按 1，从文德楼往明德楼一路上坡，桥北有小路。按 7 去厚善园，按 9 看东苑美食街，按 0 看晖园宿舍。三页共 36 个取景点。拍风景时按 C 可暂时隐藏路上的人车。
- **带着问题进教室**　自由漫游按 **Y → 8** 直达藕舫楼，在 201 调入射角，观察什么时候看不到折射光。**Y → 9** 直达长望楼。主线中同样的按键会标出入口。八座教学楼共 332 间房，新增两门选修课，原有六门课进度保留。

## v1.1.0 · 校园取景

[下载 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.1.0/Ningliu219-v1.1.0-Win64.zip)　·　[十二处机位](docs/CampusViews.md)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v1.1.0)

**F5 → Q → P** 打开校园取景。按 5 去中苑主看台，按 7 到往昔园看相风鸟，按 8 回沁园看晚自习后的灯光。可以换焦距、拍照，收起相机后接着走。

| 往昔园 · 相风鸟 | 沁园 25、26 栋 · 夜归 |
| --- | --- |
| ![圆池里的相风鸟和远处的南气园](Review/CampusViews/fountain.webp) | ![沁园夜间的宿舍窗灯、花坛和过街线](Review/CampusViews/dorm.webp) |
| **中苑主田径场 · 看台** | **滨江楼 · 南广场** |
| ![跑道旁分层看台的楼梯和栏杆](Review/CampusViews/stand.webp) | ![滨江楼前的旗台、环路与车位](Review/CampusViews/plaza.webp) |

高速行驶时，第三人称视角跟随车身移动，减少沿途景物反复跳动。车辆和行人的接触按完整的移动路径检测。慢速擦碰时会踉跄，高速正面碰撞时会被撞起，落地后起身。自由漫游按 1 开车，按住 Shift 加速。

## 校园一日

| 沁园 22 栋 · 选床铺 | 中苑老食堂 · 和室友吃晚饭 |
| --- | --- |
| ![四人宿舍样板间，两侧上床下桌，窗台上摆着两盆绿植](Review/FirstIssue/dorm.webp) | ![番茄鸡蛋面、青菜盖浇饭和金汤小馄饨三个窗口](Review/FirstIssue/canteen.webp) |
| **尚贤楼 · 第一堂天气课** | **风云赛场 · 自由射门** |
| ![坐在尚贤楼 101 教室看等压线投影，按 O 上天气课](Review/FirstIssue/weather-class.webp) | ![风云赛场自由射门练习，画面显示射门轨迹和力度](Review/FirstIssue/soccer.webp) |
| **南门 · 骑行过桥** | **气象楼 · 入夜** |
| ![南门附近的桥头，白色桥栏下是河道，前方是行政楼](Review/FirstIssue/riverside.webp) | ![树梢间的气象楼，蓝色灯带和暖黄窗灯衬着楼顶的雷达球](Review/FirstIssue/radar-night.webp) |
| **南广场 · 再见面** | **创刊号 · 给明天的风** |
| ![四位室友在气象楼前，黄衣同学比出剪刀手，红衣同学挥手](Review/FirstIssue/friends.webp) | ![校园小报，合影旁刊有明德楼南的气温和中苑主田径场的风向记录](Review/FirstIssue/paper.webp) |

## v1.0.1 · 车厢与翻栏视角修正

[下载修正版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.0.1/Ningliu219-v1.0.1-Win64.zip)　·　[十分钟试玩与常见问题](docs/Walk.md)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v1.0.1)

S8 开场外景时，轻推鼠标或按方向键会切入车厢。在车厢里环顾时，镜头从当前角度接着转。转回正中、读档、从漫游回到主线后，视角仍由你控制。列车暂停时，自动运镜也会暂停。三种列车视角都可以按 P 后用滚轮变焦。

第三人称翻栏时，镜头稍稍抬高，落地时不再突然贴近肩膀。左右 Shift 均能微调灵敏度、在漫游里配合 T 把时间倒退两小时。

旧旅程没有关联照片，或小报原图移走时，可以回南广场在室友身边按 P 重拍补图。原来关联的合影还在时，重拍只会往相册里添加照片。

## v1.0.0 · 给明天的风

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.0.0/Ningliu219-v1.0.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v1.0.0)

新生报到后的第一晚，四位室友决定一起办一份校园小报。去沁园 22 栋选张床，到老食堂留个座，再把第一堂课、第一笔观测和图书馆的阅读摘记编成创刊号。去中苑主田径场测风，或去图书馆东南边记雨，都会改变你收到的信和最后排出的版面。按 B 读信。片尾结束后直接按 P 把报纸和合影一起留在相册。若已收起小报，按 B 重新翻开。

- 55 处新增入口通往 6 个食堂、1 间四人宿舍样板间和 48 个宿舍公共自习区。放大地图，点楼名即可导航到门外。
- 131 处楼体细化外墙、窗框、空调和夜间灯光。详见[建筑与补拍清单](https://github.com/wangsh788-creator/NUIST-OpenWorld/blob/v1.0.0/docs/Facades.md)。
- 桥梁和沿河道路新增护栏，保留临水入口。车辆撞不开这些栏杆。靠近低障碍按空格翻过，在较高的边沿按住空格攀爬。第一人称可以看到自己的双手。
- 旅程中漏刷闸机会自动补登，耗时 3 个游戏内分钟，欠费会从下次充值中抵扣。按 F1 可查看当前场景的操作。
- 可接续旧旅程。移动整个 `Ningliu/Saved` 文件夹可同时迁移进度和相册。

## v0.9.0 · 风从球场来

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.9.0/Ningliu219-v0.9.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.9.0)

- 从晨光到夜色，天空、地面湿润程度和降雨随游戏时间变化。晴天和降雨都能完成巡测。
- 按 **O** 选一条观测路线。在六个站点看风向、估算降水、读气温，带着自己的数据回看巡测笔记。
- 在风云赛场和中苑主田径场的内场按 **H** 带球、挑射、罚点球或绕杆。到风云赛场西侧直道跑百米，每 25 米记录分段。
- 新增 11 类球场声音，触球、扑救、击柱、进网和发令分别触发。

## v0.8.0 · 撞击与修复

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.8.0/Ningliu219-v0.8.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.8.0)

- 开轿车或校园小公交撞树，树会沿撞击方向倒下，倒木能挡路。轻擦、急撞和树冠落地有各自的声响。
- 玻璃会碎，地面薄墙能撞穿，厚墙只塌掉受撞的一段。自由漫游还可冲开校园外围围栏。地面、楼板和隧道保留支撑。
- 按 End 打开校园报修。A / D 换地点，M 定位。清空现场后按 End 全部修复。主线损坏会保存，每处事故登记花 3 分钟。
- 修复了下车时可能误上屋顶的问题，补测了开车穿过缺口、倒车和修复后再次经过的情况。

[看 16 秒实机碰撞与修复](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.8.0/Ningliu219-v0.8.0-Impacts.mp4)

## v0.7.0 · 一起去吧

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.7.0/Ningliu219-v0.7.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.7.0)

- 按 N 打开室友邀约。阿砚、小岑、阿沐各有两件想一起做的事，碰面、完成约定再回去交付，会留下带时间和天气的纪念物。集齐后可读回信。
- 约定能同时保留三份。紫色 N 标记会带你到馆门和看台通道。进度随主线保存，自由漫游可独立体验。
- 在开阔地面按 P，数字 1 至 3 邀请室友同框，4 拍四人照，G 切换同伴动作，0 回到单人。每人首次完成邀约后可合拍，自由漫游直接开放。照片单独标记为「好友同框」。
- 修复 E1 在站间被停放车辆长时间挡住的问题。停稳后可按 R 回到可用站台，继续候车也会自动调度。
- 修复进楼时残留的校车与球场状态，以及室内墙角读档问题。保存和 F5 切换前会先校验进度，兼容旧版部分卡在桌边、书架边的存档。

## v0.6.0 · 随身出行

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.6.0/Ningliu219-v0.6.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.6.0)

- Ctrl 下蹲，逗号趴下，WASD 蹲走或匍匐。按中键或句号还可挥手、坐地、伸懒腰、比耶、仰望。空格起身。视线、步幅、净空和声音随姿态变化。
- F3 打开随身物品，提供八件外观和三组快捷搭配。F4 收起，F7 切换手持与背负，F8 轮换搭配。星剑与双月造型用于展示及拍照，不影响徒手互动。
- 相机内按 V 切换风景与人像。人像可环绕取景，室友合影会保留挥手或比耶。
- 新增游戏内 E1 东苑环线，六站循环。M 打开地图后按 L 查线路，在站台按 F 候车，按 J 快进候车。上车后可切换车内外视角、预约下车。

## v0.5.0 · 楼里楼外

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.5.0/Ningliu219-v0.5.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.5.0)

- 从老食堂一侧登上风云赛场，八片室外篮球场都能按 H 投篮，朝向另一端就能换筐。沁园 22–24 栋一侧做成约三米高的实心挡墙。中苑主田径场按实地标点定位，另有双向单圈计时和个人纪录。
- 明德楼南北两栋在室内相通。图书馆开放七层和 14 本读物。六处教学楼共 262 间教室，入座后按 O 可体验六堂[天气观察课](docs/Lessons.md)。
- 中苑老校门不设保安。除馆内陪练外，击中他人后民警会在 15 秒内赶到现场并追击。玩家与民警相距超过 100 米即可脱身。主线被抓后才会记处分或笔录，自由漫游不写入主线。
- 镜头默认值 100% 等于上版 300%，还可再调到三倍。自驾表显不变，实际行程提高 30%。重新对齐脚步和地铁报站，修复部分提示音错播语音的问题。

## v0.4.0 · 校园手记

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.4.0/Ningliu219-v0.4.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.4.0)

- 默认鼠标视角灵敏度提高 25%。按 Esc 后用左右键调整，范围 50% 到 300%。点数值或按 Home 恢复默认，两种模式共用设置。
- 按 I 翻开校园手记。16 枚印章记录初访时间和次数，按 Enter 标记下一站，按 G 翻看校园实拍。走完楼梯和驶过 S 弯分别盖章。旧旅程可补记已有出站与合影记录。
- 体育馆的电子记分牌跟随练习更新。抬头查看得分、命中数、连中和持球计时，空场时显示校园时间。
- 修正去中国气象谷的示范路线，骑车时先到校内停车点，再步行过老门与外门。

## v0.3.0 · 下车以后

[下载本版 Windows 游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.3.0/Ningliu219-v0.3.0-Win64.zip)　·　[发布说明](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.3.0)

- 主线骑车或开小公交时，在 M 地图选校外地点。沿橙线到门内，停稳按 F，就能接着走完蓝色的步行段。先按 G 改去门岗旁的停车位，原目的地也会保留。
- 车排得近时，F 优先使用手机上标出的那辆车。想先赴约，放下自有车，在 K 面板选自有车，按 R 暂停取车，回来再按一次。
- 六栋教学楼有楼名和入口楼层标识。和室友合影后还可按 P 重拍。截图失败时可以重试、取消，首次合影也能跳过图片保存。

## v0.2.0 · 穿过中苑

[Windows 游戏 · 446 MiB](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.2.0/Ningliu219-v0.2.0-Win64.zip)　·　[2 分 30 秒实机演示](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.2.0/Ningliu219-v0.2.0.mp4)　·　[离线导览与 152 张画面](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.2.0/Ningliu219-v0.2.0-Preview.zip)　·　[旧版 v0.1.0](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v0.1.0)

| ![老校门](Review/gallery/oldgate-clean.webp) | ![气象谷入口](Review/gallery/valley-clean.webp) |
| --- | --- |
| 中苑老校门没有保安，往南走到外围校界才有查验点。 | 过街到中国气象谷。沿步道穿过六栋楼之间的连廊。 |
| ![文畅通道人行楼梯](Review/gallery/wcstairs-clean.webp) | ![车行弯道](Review/gallery/wccurve-clean.webp) |
| 去文德楼南侧，步行走楼梯。 | 车行道从另一侧下坡，过 S 弯再爬坡。 |
| ![投影课件](Review/gallery/study3roomslide-clean.webp) | ![体育馆主场](Review/gallery/gymbleachers-clean.webp) |
| 六栋教学楼可进入。按 F 入座，按 G 翻页，L 关灯。 | 进主馆按 H 投篮，自由漫游按 U 开始对练。 |

### 骑行、校门和互动

- 骑车时 A 向左，D 向右。骑手随车身倾斜，速度和地面湿滑程度会影响转弯。树干、墙面和路灯都参与碰撞。
- 主线中，主角的自有车没有通行证。共享车有校内通行权，外门仍需停好车再步行出校。被拖走的自有车有两条返校支线，在游戏提示变绿时按 X，或按 J 找到抛车点，蓄满力松开 G。
- 自由漫游可以骑两种车双向过门、闯卡、飞行或传送。主线中动手需长按确认，松手可取消。被抓后会触发校内处分或派出所笔录。人物、任务、通行规则与后果均为虚构设计。

## 开发和影像

[构建与独立测试](docs/SourceBuild.md)　·　[开发指南](docs/Development.md)　·　[校园地标](Models/Landmarks/README.md)　·　[场地资料与还原范围](docs/SiteNotes.md)　·　[文件校验](docs/Win64.sha256)

`Unreal/Source/Ningliu` 是游戏代码。`Play` 存放模型、导航、贴图、音效与 49 张相册图片。`Models` 和 `tools` 包含场景生成脚本、地标模型和测试。室内布局与部分道路尺寸根据游戏玩法设计，场地资料页列出了参考来源和设计取舍。

[49 张原尺寸航拍](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/aerial-v1)可单独下载，已移除定位和设备元数据。摄影作品按[影像使用说明](docs/Aerials.md)授权。原创程序采用 [MIT 许可证](LICENSE)。地图数据来自 [© OpenStreetMap contributors](https://www.openstreetmap.org/copyright)，适用 ODbL 1.0。引擎、音频及其他组件详见[素材与许可](docs/Assets.txt)。

本项目为个人创作，与学校和运营单位无隶属关系。
