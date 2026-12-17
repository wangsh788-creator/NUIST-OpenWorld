# 给明天的风 · 90 秒原版

新版可下载 [60 秒剧情片](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.1.0/Ningliu219-v1.1.0-Trailer.mp4)，或查看[镜头表、音效与配乐工程](../Music/FirstDay/README.md)。本页保留 v1.0.1 的原版制作记录。

[下载 90 秒宣传片](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.0.1/Ningliu219-v1.0.1-Trailer.mp4)　·　[下载同版游戏](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/tag/v1.0.1)　·　[十分钟试玩路线](Walk.md)

[![影片封面，夜色中的气象楼与宁六路 219 号片名](../Review/FirstIssue/cover.webp)](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.0.1/Ningliu219-v1.0.1-Trailer.mp4)

从 S8 车窗望出去，到给四个室友印一张小报，片子沿着创刊号的测风路线走了一遍。游戏里也可以换去图书馆东南边记雨，让第二天的天气和报纸一起变。

## 看片指南

| 时间 | 画面 | 在游戏里试一试 |
| --- | --- | --- |
| 00:00–00:20 | 气象楼的晨光、S8 进站、站名与樱花大道 | 车厢里用鼠标环顾，按 V 切换视角。在闸机前按 F 刷码。 |
| 00:20–00:30 | 第一张四人合影、沁园 22 栋、老食堂 | 站到气象楼南广场的室友旁，按 P 取景、Enter 拍照。按 B 打开来信。 |
| 00:30–00:48 | 教室、楼间连廊、书架与风向观测 | 小报路线选测风，按来信前往中苑主田径场。片中的 09:51 东风来自这次取样。 |
| 00:48–00:57 | 短跑、射门和风云赛场 3 号篮球场 | 风云赛场外侧是篮球场。按 H 开始投篮，按住鼠标左键蓄力，指针进入绿区时松开。 |
| 00:57–01:12 | 骑行、文畅通道的人行楼梯和 S 形车道、翻栏、树木与玻璃破坏 | 按 F5 进入自由漫游。这里的碰撞是为演示设置的游戏场景，漫游进度与主线分开。 |
| 01:12–01:30 | 中国气象谷、雨中的校园、南广场重聚与创刊号 | 片尾结束，创刊号自动打开，直接按 P 保存整版。收起后按 B 重新翻开。 |

## 录制方法

画面由 v1.0.1 Windows 游戏在固定时间步下离屏渲染。32 个镜头由[分镜脚本](../Unreal/Source/Ningliu/Film/TrailerFilm.inl)和[球场控制脚本](../Unreal/Source/Ningliu/Film/TrailerSports.inl)安排人物位置、天气、操作和机位。部分镜头使用专用摄影机，部分场景从预设的任务进度开始。影片经过剪辑，实际游玩需自行移动和完成任务。

第 712 帧触发快门，第 713 帧成为报纸配图。观测镜头采到的记录会带到第 2460 帧的报纸上。校园小报的两个观测点分别是明德楼南和中苑主田径场。片中读取的风速为 2.6 米/秒，实际读数随游戏里的天气和时间变化。

音乐用[《云隙初见》](../Music/Cloudbreak/README.md)的主混。游戏音效由引擎按原始时序录下。后期在第 3.54 秒引入游戏内的 S8 报站录音，叠加片名与短笺，另附一条可关闭的[简体中文字幕轨](../tools/trailer.zh.srt)。录制目录与主线存档、玩家相册分开，录制过程不读取麦克风和桌面画面。

## 在 Windows 上重新导出

从[源码仓库](https://github.com/wangsh788-creator/NUIST-OpenWorld)获取本页配套脚本，并解压 v1.0.1 Windows 游戏。建议预留 20 GB 临时空间。使用 PowerShell 7、Python 3.13、.NET Framework 4 的 C# 编译器和支持 libx264、AAC、mov_text 及 loudnorm 的 FFmpeg。片名字体使用微软雅黑、华文行楷、Bahnschrift 和 Segoe UI。缺少某种字体时排版会有差异。

在仓库根目录运行以下命令，把 `$game` 设为解压后包含启动器 `Ningliu.exe` 的文件夹。脚本使用新目录，不会覆盖同名录制或 MP4。再次运行时，给 `$tag` 换个名字。

```powershell
$game = 'D:\Games\宁六路219号'
$tag = 'first'
python -m pip install numpy scipy Pillow soundfile imageio-ffmpeg
$ff = python -c "import imageio_ffmpeg as f; print(f.get_ffmpeg_exe())"
python -B Music/Cloudbreak/src/render.py
python -B Music/Cloudbreak/src/check.py
.\tools\trailer-record.ps1 -GameDir $game -Tag $tag
.\tools\trailer-encode.ps1 -Tag $tag -FFmpeg $ff
```

原始画面和混音在 `.work/trailer-first`，成片在 `.work/Ningliu219-first.mp4`。编码脚本也能用 `-Score` 指定单独合成的主混 WAV，用 `-Output` 指定新文件名。不同显卡和字体渲染器可能产生像素差异。

## 校验

发布的 MP4 共 2,700 帧，1920 × 1080，30 fps，时长 90.000 秒。音频为 AAC 48 kHz 立体声，实测综合响度 −15.84 LUFS，真峰值 −2.13 dBTP。12 个事件相对游戏帧的最大绝对偏差为 11.67 毫秒，编码前后没有测到新增偏移。[下载 SHA-256 校验文件](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v1.0.1/Ningliu219-v1.0.1-Trailer.mp4.sha256)

- [逐帧检查](../tools/check_frames.py)验证解码、尺寸、亮度和剪切点，[连续性检查](../tools/jumps.py)比较同一镜头的相邻画面。静止的信件和报纸按阅读画面处理。
- [录音检查](../tools/check_trailer.py)核对 12 个声音事件的时刻，另查测风与报纸记录、树木和玻璃首次接触帧。开头的报站属于后期混入的人声，单独听校。
- [成片检查](../tools/check_delivery.py)校验时间戳、编码、声道、字幕轨及 12 个音效的时间差。可用以下命令单独运行反例测试。这些测试只测文件内的同步，耳机、显示器和播放器延迟不在测量范围内。

```powershell
python -B tools/test_delivery_streams.py --ffmpeg $ff
python -B tools/test_delivery.py ".work/trailer-$tag" Music/Cloudbreak/mix/Cloudbreak-Main.wav --bitrate 256k --ffmpeg $ff
```

地图数据来自 [© OpenStreetMap contributors](https://www.openstreetmap.org/copyright)，适用 ODbL 1.0。详见[素材与许可](Assets.txt)。本作为个人创作，故事、角色和游戏规则均为虚构。
