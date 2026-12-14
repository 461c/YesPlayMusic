# YesPlayMusic Next 0.3 · Windows x64

[下载带可选 API 启动器的 ZIP](https://github.com/461c/YesPlayMusic/raw/refs/heads/Win64-Next/YesPlayMusic-Next-Win64.zip) · [独立 EXE](https://github.com/461c/YesPlayMusic/raw/refs/heads/Win64-Next/YesPlayMusic-Next-x64.exe) · [代码、使用指南和限制](https://github.com/461c/YesPlayMusic/tree/418629edf2eafef77026ec7bdc7bcb80c6021f63) · [0.2 回退](https://github.com/461c/YesPlayMusic/raw/83575be32ca6c14efcd1ac8dd12cc8682df8134e/YesPlayMusic-Next-x64.exe)

请退出旧播放器并备份 %LOCALAPPDATA%\YesPlayMusicNext。独立 EXE 可用于本地播放、公开搜索和榜单。账号、离线下载等功能需要可信的本地 API。解压 ZIP、安装 Node.js LTS 后运行 Start-API.cmd，首次安装依赖需要联网。服务启动后运行 EXE，点击“登录”即可进入扫码流程。已有本地兼容服务则无需再启动第二个。

此为未签名预览版。使用 PowerShell 的 Get-FileHash 与 SHA256SUMS.txt 核对。已验证交叉构建、压缩包和模拟接口，尚未实测新版的 Windows 音视频输出、真实在线服务和内存占用。独立 API 进程另占内存。

以下是原生界面代码的模拟渲染预览，Windows 控件与字体可能略有差异。

![首页](Home.jpg)

![账号与音乐库](Account.jpg)
