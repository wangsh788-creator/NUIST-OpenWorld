# 校园外墙材质与许可

本目录保留 11 张从 [Poly Haven](https://polyhaven.com/) 取得的 1024 像素漫反射图。它们适用 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)，可修改并随项目再分发。[Poly Haven 许可页](https://polyhaven.com/license) 说明了资源文件的授权范围。作者、原始文件地址、来源页面、大小、原始 MD5 与本次下载的 SHA-256 见 [sources.json](sources.json)。游戏运行、常规构建和贴图重建都无需联网。

| 原始材质与链接 | 原作者 | 在游戏中的用途 |
| --- | --- | --- |
| [Concrete Tile Facade](https://polyhaven.com/a/concrete_tile_facade) | Charlotte Baglioni | 中苑新食堂、蓝灰教学楼窗下板 |
| [Rectangular Facade Tiles 02](https://polyhaven.com/a/rectangular_facade_tiles_02) | Charlotte Baglioni | 晖园、东苑食堂、部分专模外墙 |
| [White Plaster 02](https://polyhaven.com/a/white_plaster_02) | Rob Tuytel | 文园、教职工食堂、教学楼浅色墙面 |
| [Long White Tiles](https://polyhaven.com/a/long_white_tiles) | Jenelle van Heerden、Sergej Majboroda | 沁园、中苑老食堂、浅色教学楼、弧形封窗 |
| [Granite Tile 03](https://polyhaven.com/a/granite_tile_03) | Charlotte Baglioni | 通用楼体石材勒脚、食堂窗边、专模花岗石 |
| [Concrete Wall 007](https://polyhaven.com/a/concrete_wall_007) | Dario Barresi、Rico Cilliers、Charlotte Baglioni | 硕园、阳台腰线、教学楼楼层分缝、餐饮图标底板 |
| [Red Brick](https://polyhaven.com/a/red_brick) | Rob Tuytel | 硕园局部暖色砖带 |
| [Beige Wall 001](https://polyhaven.com/a/beige_wall_001) | Dimitrios Savva、Rico Cilliers | 西苑老食堂、米色教学楼底材 |
| [Square Concrete Pavers](https://polyhaven.com/a/square_concrete_pavers) | Amal Kumar | 有名宿舍与食堂门前的铺装 |
| [Rectangular Facade Tiles](https://polyhaven.com/a/rectangular_facade_tiles) | Charlotte Baglioni | 西苑新食堂、蓝灰教学楼 |
| [Clay Roof Tiles 02](https://polyhaven.com/a/clay_roof_tiles_02) | Amal Kumar | 宿舍坡屋面 |

墙色、砖缝尺度和开间比例按游戏场景调整。窗框、窗扇、窗帘、门把手、护栏、外机、铭牌、餐饮图形和檐口由项目程序绘制，文字使用本机字体栅格化，未打包字体文件。校方网页与项目照片只用来核对建筑线索，未从中裁取任何纹理。

[approaches.json](approaches.json) 保存游戏门前到道路的步行线，采用项目局部米制坐标。其底图及道路数据来自 [© OpenStreetMap 贡献者](https://www.openstreetmap.org/copyright)，适用 [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/)。步行线按游戏内障碍和道路计算，现实通行请以现场指引为准。CC0 仅指上表 11 张材质。

## 离线重建

在项目根目录运行 `python -B tools/facade_textures.py` 会先校验原始纹理，再重建 `Play/art/dorm.jpg`、`office.jpg` 与 `college.jpg`。脚本需要 Pillow 和 NumPy。默认采用 Windows 的微软雅黑粗体，可通过 `NINGLIU_SIGN_FONT` 指定有中文字符的字体文件。改用其他字体时请复查门牌宽度。材质页排布由 `tools/facade_design.py` 管理，需与 `tools/facade_skin.py` 烘焙的网格配套使用。
