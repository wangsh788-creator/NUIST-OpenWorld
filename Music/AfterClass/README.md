# 下课以后 · 《宁六路219号》校园漫游

44 秒，23 个镜头，1920 × 1080，30 帧/秒。S8 报站带出九柱门，后半段从球场切回沁园，以室友合影和气象楼夜景收尾。

[剪辑清单](shots.csv)按成片顺序排列，帧号从 0 开始。每行从 `source` 指定的序列取 `in_frame` 起连续 `frames` 帧，放在成片的 `out_frame`。声音列 `audio_A` 是 A 组游戏录音的起始帧，留空表示该镜头只用配乐及另加的游戏音效。

## 素材

| 组 | 录制时间（北京时间） | 仓库内目录 | 内容 |
|---|---|---|---|
| A | 2026-12-17 03:42–03:52 | `.work/trailer-final101` | [《给明天的风》](../../docs/Trailer.md)的 v1.0.1 无字画面，2700 帧，含原声 `mix.wav` |
| B | 2026-12-16 21:42–22:01 | `.work/frames-reel8` | 早期 Windows 版 [Film 演示](../../Unreal/Source/Ningliu/Film/CampusFilm.cpp) 的 4500 帧，采用其中的列车前视、教学楼走廊、体育馆和游泳 |
| N | 2026-12-17 09:38–09:40 | `.work/trailer-spring11A` | 新录制的 [5 个机位](../../Unreal/Source/Ningliu/CampusFrames.h)，每段 90 帧，按滨江楼南广场、沁园晚霞、中苑主田径场、揽江与阅江、沁园 36·37 栋排列 |

以上均为原生游戏离屏录制，文件从 `frame_00000.png` 开始。N 组每段选取 60 帧，合计 10 秒。仓库只收录脚本和片单。用后续版本重录时，建筑、机位、遮挡和光照都可能变化，请检查新录制的画面和入点。不同编码器、线程调度与字体版本也可能使输出文件的哈希不同。

## 从仓库根目录重制

使用 Windows、PowerShell 7 和 Python 3.11 或更新版本。片名使用微软雅黑、华文行楷、Bahnschrift 及 Segoe UI。安装依赖后，可单独生成配乐。

```powershell
python -m pip install numpy scipy Pillow soundfile imageio-ffmpeg
python -B Music/AfterClass/build.py --score-only --out .work/after-class-music
```

已有三组帧序列可直接跳到剪辑。重新录制约需 22 GB 的帧序列空间，另留出编译和后期空间。A、B 组需要在 `artifacts/Windows` 放好含 `Ningliu.exe` 的游戏包，N 组按[原生项目说明](../../README.md)准备 Unreal Engine 5.9 和编辑器资源。下面的录制命令用于全新目录，重录时换用新的 `Tag` 和 `Take`。

```powershell
./tools/trailer-record.ps1 -GameDir artifacts/Windows -Tag final101
./tools/review.ps1 -Suite Film -Directory artifacts/Windows -Take reel8
./tools/ue.ps1 -Task build -Tag spring11A
./tools/ue.ps1 -Task trailer -Tag spring11A -Extra '-NingPostcards -NingShots=3,2,9,1,4'
```

[剪辑入口](build.py)默认使用表中目录，也支持显式指定路径。FFmpeg 可通过 `--ffmpeg` 指定，默认先查找 PATH，再用 imageio-ffmpeg。

```powershell
python -B Music/AfterClass/build.py --a .work/trailer-final101 --b .work/frames-reel8 --new .work/trailer-spring11A --out .work/after-class
python -B Music/AfterClass/build.py --check-only --out .work/after-class
```

输出目录包含配乐 `score.wav`、混音 `master.wav`、成片 `spring.mp4`、分镜预览 `proof.jpg` 和检查记录 `verified.json`。检查会解码全部 1320 帧、确认每声道 2,112,000 个采样，并将报站、闸机、球场和快门共 10 处声音与计划帧对齐比对。再次完整导出时改用新的 `--out` 目录。

## 音乐与署名

[《下课以后》](music.py)为本片新写的器乐曲，四四拍，120 BPM，22 小节。钢琴、吉他、贝司、打击乐和泛音由项目内[《云隙初见》的合成乐器](../Cloudbreak/src/instruments.py)及[空间响应](../Cloudbreak/src/acoustics.py)生成。[混音](audio.py)使用 A 组原声与游戏自带的 `Play/sound` 报站、列车、校园环境声和快门声。第 8 秒和第 30 秒的 N 组画面沿用了 A 组室外底声。

代码及乐谱随仓库采用 [MIT 许可](../../LICENSE)。地图数据 © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright)。其余游戏素材的出处见[资产说明](../../docs/Assets.txt)。
