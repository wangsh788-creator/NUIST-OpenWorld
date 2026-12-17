# 窗边的光 · 《四座楼》剪辑存档

校园建筑短片，39 秒，1920 × 1080，30 帧/秒。图书馆、尚贤楼、明德楼和体育馆各占三个镜头，以气象楼夜景结束。新生赴约与校报故事片的脚本在 [FirstDay](../FirstDay/README.md)。

[片单](shots.csv)对应 2026 年 12 月 17 日北京时间 09:54 至 09:59 录制的 [13 个游戏机位](../../Unreal/Source/Ningliu/Film/ArchitectureFilm.inl)。素材位于 `.work/trailer-arch11A`，从 `frame_00000.png` 起，共 1365 帧。每组 105 帧，取组内第 7 至第 96 帧，帧号自零起算。第 3 镜为读者服务台。每镜恰好一小节，时长 3 秒。

[原创配乐](make_score.py)采用四四拍，80 BPM。钢琴、吉他、弦乐、鼓与贝司由项目内[合成乐器](../Cloudbreak/src/instruments.py)及[声场](../Cloudbreak/src/acoustics.py)生成。风声、鸟鸣和翻纸声由脚本合成。每组首镜的[文字和引线](flourish.py)用首、中、末三个采样点跟随建筑边缘，调整机位后需复核坐标。

## 重制

在仓库根目录使用 PowerShell 7、Windows 与 Python 3.11 或更新版本。字幕使用华文中宋、微软雅黑、Garamond 和 Segoe UI。仅在没有原片时按[引擎说明](../../README.md)编译和录制。更新游戏后重新录制，视角、贴图、天气和光照可能变化。

```powershell
./tools/ue.ps1 -Task build -Tag arch11A
./tools/ue.ps1 -Task trailer -Tag arch11A -Extra '-NingArchitecture -NingShots=1,2,3,4,5,6,7,8,9,10,11,12,13'
```

```powershell
python -m pip install numpy scipy Pillow soundfile imageio-ffmpeg
python -B Music/WindowLight/make_score.py
python -B Music/WindowLight/encode.py
python -B Music/WindowLight/verify.py
```

输出到 `.work/window-light`，包括 `score.wav`、`ambience.wav`、`master.wav`、`WindowLight.mp4`、`verified.jpg` 和 `verified.json`。[编码脚本](encode.py)遇到已有同名视频将停止。[验收脚本](verify.py)可用 `--movie`、`--master` 和 `--out` 指定其他路径，检查完整 1170 帧、每声道 1,872,000 个采样和 13 处音轨同步点。归档版实测 −16.04 LUFS，真峰值 −2.25 dBTP。

代码和乐谱随仓库采用 [MIT 许可](../../LICENSE)。地图数据 © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright)。游戏素材来源见[资产说明](../../docs/Assets.txt)。
