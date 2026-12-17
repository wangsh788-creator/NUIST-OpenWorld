# 第一天，气象楼前见

S8 报站声刚落，室友群里就约好了傍晚的合影。大家想办份小报，首期只印四张。新生骑车去图书馆、听课、记下东风、打球、和室友吃饭。快门响起，合影收进《给明天的风》创刊号，风向和那碗馄饨也上了版。

60 秒，22 镜，1920 × 1080，30 帧/秒。素材来自不同版本的游戏实录。剪辑把游戏里的多段经历串成一天，三条室友群消息、报站字幕、取景角标和片名为本片后期设计。校报版面与四人合影均出自游戏。

## 片单和素材

[片单](shots.csv)以零为起点。每行从 `source` 中的 `in_frame` 起取 `frames` 帧，放到成片的 `out_frame`。五组原片均从 `frame_00000.png` 开始，录制时间为北京时间。

| 组 | 录制时间 | 仓库内目录 | 入选内容 |
|---|---|---|---|
| A | 2026-12-17 03:42–03:52 | `.work/trailer-final101` | [《给明天的风》](../../docs/Trailer.md) v1.0.1，2700 帧及 `mix.wav`。列车、出闸、进校、宿舍、风向笔记、投篮、食堂、合影与创刊号 |
| B | 2026-12-16 21:42–22:01 | `.work/frames-reel8` | 早期 Windows 版 [Film 演示](../../Unreal/Source/Ningliu/Film/CampusFilm.cpp)，4500 帧中选取进站前视 |
| N | 2026-12-17 09:54–09:59 | `.work/trailer-arch11A` | [建筑镜头](../../Unreal/Source/Ningliu/Film/ArchitectureFilm.inl)，每段 105 帧，共 13 段。选取图书馆门楣和读者服务台、尚贤楼教室、明德双楼、体育馆看台、气象楼夜景 |
| P | 2026-12-17 09:38–09:40 | `.work/trailer-spring11A` | [校园明信片](../../Unreal/Source/Ningliu/CampusFrames.h)，每段 90 帧，选用第 2 段沁园晚霞的第 107 至 166 帧 |
| S | 2026-12-17 10:15–10:17 | `.work/trailer-story11A` | [新生跟拍](../../Unreal/Source/Ningliu/Film/ArrivalFilm.inl)，每段 120 帧，共 5 段。依录制顺序为骑到图书馆、上尚贤楼台阶、穿过明德楼连廊、跑向室友、走向体育馆 |

片单中 R 为后期合成镜头。第 50.8 秒从 A 组第 713 帧的四人合影开始，按[校报裁切规则](../../Unreal/Source/Ningliu/HUD/StoryHUD.inl)对齐 A 组第 2488 帧的创刊号照片。全版拉远后，左右栏的文字一并浮现。R 的 171 帧表示合成时长。

## 从仓库根目录重制

Windows、PowerShell 7、Python 3.11 或更新版本。字幕使用微软雅黑、华文中宋、华文行楷、Garamond 和 Segoe UI。FFmpeg 先查找系统 PATH，再查找 imageio-ffmpeg，也可用 `--ffmpeg` 指定。仓库只保留源码、字幕和片单。

```powershell
python -m pip install numpy scipy Pillow soundfile imageio-ffmpeg
python -B Music/FirstDay/build.py --stage score --out .work/first-day-music
```

有五组原片时可直接跳过录制。需要重录时，准备含 `Ningliu.exe` 的 Windows 包和[原生项目编辑器环境](../../README.md)。下列命令面向尚未使用的标签。若本地已有原片，请使用新的 `Tag` 和 `Take`，并在剪辑时指定相应目录。

```powershell
./tools/trailer-record.ps1 -GameDir artifacts/Windows -Tag final101
./tools/review.ps1 -Suite Film -Directory artifacts/Windows -Take reel8
./tools/ue.ps1 -Task build -Tag story11A
./tools/ue.ps1 -Task trailer -Tag arch11A -Extra '-NingArchitecture -NingShots=1,2,3,4,5,6,7,8,9,10,11,12,13'
./tools/ue.ps1 -Task trailer -Tag spring11A -Extra '-NingPostcards -NingShots=3,2'
./tools/ue.ps1 -Task trailer -Tag story11A -Extra '-NingArrival -NingShots=1,2,3,4,5'
```

原 P 组使用 `-NingShots=3,2,9,1,4`。这里只重录前两段，保留第 2 段的起始帧号。机位、模型、光照、遮挡和校报排版随游戏版本变化，换版本重录后请先检查入点、快门时刻和校报位置。

```powershell
python -B Music/FirstDay/build.py --stage proof --out .work/first-day
python -B Music/FirstDay/build.py --a .work/trailer-final101 --b .work/frames-reel8 --n .work/trailer-arch11A --p .work/trailer-spring11A --s .work/trailer-story11A --out .work/first-day
python -B Music/FirstDay/build.py --stage check --out .work/first-day
```

[构建入口](build.py)默认依序执行 `score`、`mix`、`film` 与 `check`。`proof` 独立生成分镜预览。再次完整导出请换用新目录。输出包括 `score.wav`、`master.wav`、`FirstDay.mp4`、`verified.jpg` 和 `verified.json`，成片内带可选的[简体中文字幕](captions.zh.srt)。

[验收脚本](verify.py)解码全部 1800 帧，检查各镜头动态、校报合影、每声道 2,880,000 个采样、10 个游戏声音事件和 20 处音轨同步点。首版验收的综合响度为 −15.65 LUFS，真峰值 −2.20 dBTP。字体和编码器版本可能影响复刻结果。

## 声音及署名

[《一人一份》](music.py)为本片新写的器乐曲，F 大调，四四拍，120 BPM，30 小节。钢琴、吉他、弦乐、贝司、打击乐和泛音使用项目内[合成乐器](../Cloudbreak/src/instruments.py)和[声场](../Cloudbreak/src/acoustics.py)。快门前让出一拍，翻纸时带回钢琴。

[混音](soundtrack.py)使用 A 组同期游戏声与 `Play/sound` 自带的 S8 报站、列车、消息、电动车、脚步、快门和校园环境声，翻纸声由脚本合成。代码与乐谱随项目采用 [MIT 许可](../../LICENSE)。地图数据 © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright)。游戏素材详见[资产说明](../../docs/Assets.txt)。
