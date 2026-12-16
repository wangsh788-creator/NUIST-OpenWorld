# 宁六路 219 号 · v0.1.0

南京信息工程大学校园开放世界游戏，单机中文版。第一天，16:32 从 S8 线出发，赶在 17:30 前到气象楼南广场和室友合影。

**[下载 Windows 版 · 419 MiB](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.1.0/Ningliu219-v0.1.0-Win64.zip)**　·　[完整性校验](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.1.0/Ningliu219-v0.1.0-Win64.zip.sha256)　·　[90 秒实机演示](https://github.com/wangsh788-creator/NUIST-OpenWorld/releases/download/v0.1.0/Ningliu219-v0.1.0.mp4)

将游戏完整解压到一个新的可写目录，双击 `宁六路219号/Ningliu.exe`。无需安装虚幻编辑器。打开「新生报到」开始剧情，按 F5 切换自由漫游。车门打开按 F 下车，按 J 自动走到闸机，按 F 刷码。按 K 找车、M 看地图、Tab 打开手机。[查看详细操作说明](docs/Native.txt)

![校园实景](Play/art/LocalPhotos/27.jpg)

## 从源码启动

使用 Windows x64、Unreal Engine 5.9 和适配的 MSVC C++ 工具链。先在解压后的源码根目录运行下方命令，随后生成项目文件，编译 NingliuEditor 的 Development Editor / Win64 目标，打开 `Unreal/Ningliu.uproject` 运行。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\prepare-source.ps1
```

此标签保存第一版的 C++ 源码、场景数据及运行资源。安装包保留当时的原始字节，包含 13 张内置照片。源码准备脚本只复制这一版需要的 70 项资源。另有 [49 幅校园影像及原尺寸下载](docs/Aerials.md)。

个人创作，地理、交通、剧情和校内管理均有艺术加工。原创程序采用 [MIT 许可](LICENSE)。地图数据来自 © OpenStreetMap contributors，依据 ODbL 提供。[素材、引擎与第三方许可](docs/Assets.txt)适用于本版本。历史包内关于「仅在本机使用」的文字记录了打包当时的状态，本次由作者公开。

