# 南信大校园地标

本目录包含 16 个地标模型的生成脚本、网格和碰撞数据。14 个建筑模型替换了地图中的 19 个建筑轮廓，其中中国气象谷的六栋楼合用一个模型。另有东苑九柱校门和中苑南京气象学院老校门。各处尺寸均为游戏参数。

从老校门前往气象谷、文德楼南侧或东苑体育馆，可参考[场地资料与通行路线](../../docs/SiteNotes.md)。

| 脚本 | 导出文件（省略 .json） | 识别点与活动范围 |
| --- | --- | --- |
| [gate.py](gate.py) | east_gate | 九根祥云柱、浑天仪、辟邪、校名石，两侧留出车道 |
| [old_gate.py](old_gate.py) | old_gate | 中苑老校门，暖褐砖墙、金字校训、黑色校名，三条通道均可穿行 |
| [valley.py](valley.py) | valley | 中国气象谷，六栋建筑、两处连廊和老校门外的步行广场 |
| [sports.py](sports.py) | sports | 东苑体育馆，南广场、弧形屋顶、主馆篮球场、看台和北侧训练馆 |
| [weather.py](weather.py) | weather | 气象楼，五边形和六边形拼合雷达罩、铁架、两面悬空校名、弧形北窗及蓝金灯带 |
| [library.py](library.py) | library | 图书馆，六根灰白槽柱、券窗、金字及屋顶采光井，南北双入口和南广场铜鼎 |
| [yifu.py](yifu.py) | yifu、academy_nw、academy_ne、academy_se | 逸夫楼钟塔、坡屋顶、连廊与三组学院建筑 |
| [technology.py](technology.py) | technology | 信息科技大楼和临江楼裙楼，夜间灯带，东侧楼梯通向约 4.07 米和 8.32 米平台 |
| [binjiang.py](binjiang.py) | binjiang | 滨江楼南北两翼和架空连桥，可穿过中部广场 |
| [office.py](office.py) | office | 东苑行政楼中庭、圆筒楼梯间、遮阳板，南北入口相通 |
| [wende.py](wende.py) | wende | 文德楼南北采光庭、斜撑和三处入口楼梯 |
| [mingde.py](mingde.py) | mingde | 明德楼圆弧玻璃转角和南楼外置折返梯，可走首层门前台阶 |
| [shangxian.py](shangxian.py) | shangxian | 尚贤楼，浅杏色窗间墙、分层遮阳板、六级台阶、方塔、庭院灯和远景铜像 |

体育馆的室内场地和看台随模型导出。尚贤楼、明德楼、文德楼、南阶教室、逸夫楼和滨江楼的室内空间由 [TeachingPlan.cpp](../../Unreal/Source/Ningliu/TeachingPlan.cpp) 和 [TeachingScene.cpp](../../Unreal/Source/Ningliu/TeachingScene.cpp) 在运行时生成。教室分配和陈设为游戏设计。明德楼外侧折返梯的上层仅供展示，楼层间可走室内楼梯。

## 生成与检查

常规编译可直接使用仓库中的资源。修改地标时，先按[开发指南](../../docs/Development.md#重建场景与模型)准备 Python 环境和地图数据。气象谷脚本从地图摘录中读取六栋楼的轮廓。字牌使用 Windows 本机字体的字形轮廓，游戏数据中不含字体文件。

下面的 PowerShell 命令从仓库根目录运行，沿用开发指南中的 `$py`。只改一个地标时，运行对应的脚本即可。

```powershell
foreach ($script in 'gate','old_gate','valley','sports','weather','library','yifu','technology','binjiang','office','wende','mingde','shangxian') {
    & $py ".\Models\Landmarks\$script.py"
    if ($LASTEXITCODE -ne 0) { throw $script }
}
& $py .\Models\Landmarks\verify_sites.py
```

导出后，按开发指南重建场景、导航和地图，同步到 UE 后再做通行测试。以下命令均在本目录执行，`python` 需指向上面的 Python 环境。

- [verify_sites.py](verify_sites.py) 检查 16 份网格的索引、绕序、法线和碰撞轮廓，并沿 25 条路线采样检查净空与台阶高度。脚本还检查老校门的三个门洞，以及气象楼雷达罩的 12 个五边形、110 个六边形和 240 个三片交点。
- [test-play.cmd](test-play.cmd) 用 MSVC 编译移动测试，读取 `Unreal/Content/Campus/assets/routes.dat`。每条路线正反向各走一次、冲刺一次，分别按每秒 30、60、144 帧运行，共 300 次。已有测试程序时，运行 `python verify_sites.py --play` 可直接复查。
- `python verify_sites.py --drive-gate` 在 `review` 下临时编译老校门车辆测试。轿车走中间门洞的左、中、右三个位置，私人电动车和共享电动车各走三个门洞。每个位置都测试两个方向、晴雨两种天气、两档速度和三种帧率，共 216 次。
- [test_venues.cpp](../../tools/test_venues.cpp) 另查气象谷步道、体育馆内外和文畅通道。运行方法见[源码运行指南](../../docs/SourceBuild.md#运行独立模拟测试)。
- `node review.cjs technology weather` 可生成信息科技大楼和气象楼的日景预览。`python verify_sites.py --detail` 可生成老校门、气象楼、图书馆和尚贤楼的近景。预览需要本机 Edge 和装在 `.work/tools/node_modules` 下的 esbuild、three、playwright-core，图像输出到 `review`。

## 坐标与数据

长度单位为米。模型的 `origin` 为世界平面坐标 [东, 南]。`parts` 的每个材质分组含展平的三维顶点 `v`、单位法线 `n` 和从 0 开始的逆时针三角面索引 `i`。顶点使用相对原点的 [东, 北, 上] 坐标，生成时已旋转到实际方位。因此局部点 (a, b, c) 的世界平面坐标为 (origin[0] + a, origin[1] - b)，高度为 c。

- `replace` 列出需从通用建筑中替换的 OSM 要素编号。
- `buildingBlockers` 提供首层实体范围。`overheads` 和 `canopies` 每项为 [轮廓, 顶面高度, 底面高度]，可给雨棚、栏杆和连廊分配不同的碰撞高度。模型提供 `buildingBlockers` 或 `overheads` 时，[校园生成脚本](../../tools/campus.py)会关闭对应 OSM 建筑的整体碰撞。
- `blockers` 为矮墙、门柱等多边形障碍。`columns` 每项为 [东, 南, 半径]。
- `steps` 每项为 [轮廓, 顶面高度]。台阶重叠处取最高面。所有碰撞和台阶轮廓都已是世界平面坐标。
- 老校门中心取 [-1885.576, 393.448]，局部横轴从正东转北 7.47°。模型位于道路 594682485 与 586028697 交点以北约 12 米，`replace` 留空。净空检查覆盖中间 5.42 米宽、两侧各 1.92 米宽的连续区域，测得净高均为 5.85 米。

## 参考依据

- 地图轮廓和道路位置来自 [© OpenStreetMap contributors，ODbL 1.0](https://www.openstreetmap.org/copyright)。
- 项目作者公开了 [49 幅校园影像](../../docs/Aerials.md)，供核对建筑方位、屋顶和周边道路。用于核对门厅、字牌和其他近景细节的手机参考照片未公开，也未用作游戏贴图。
- 图书馆外观参考学校发布的[校园十景图书馆影像](https://www.nuist.edu.cn/info/1092/63355.htm)。
- 九柱造型参照[南信大校史馆的建设记录](https://xs.nuist.edu.cn/xszl/fzlc/zxts_2000__j/tjbz.htm)和[学校招生材料中的祥云柱说明](https://webs.nuist.edu.cn/_s17/2022/0627/c1134a199657/page.psp)。
- 信息科技大楼的 19 层主楼和 6 层裙楼按[南信大奠基报道](https://news.nuist.edu.cn/info/1002/121088.htm)确定。
