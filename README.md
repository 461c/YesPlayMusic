# YesPlayMusic Next 0.2 · Windows x64

[下载便携版 EXE](https://github.com/461c/YesPlayMusic/raw/refs/heads/Win64-Next/YesPlayMusic-Next-x64.exe) · [源码与使用说明](https://github.com/461c/YesPlayMusic/tree/7cff24d45b8124ab704fd30231bbfd4e593a02b4) · [上一个本地播放版本](https://github.com/461c/YesPlayMusic/raw/8a4582d7fde798973040547e624812da544fb198/YesPlayMusic-Next-x64.exe)

直接运行，支持本地曲库、公开搜索、歌单、同步歌词、托盘和深浅色界面。无需安装 Node.js 或 Electron。首次使用建议先试本地 MP3。在线结果依赖第三方接口和曲目播放权限，暂未实现账号登录。Ctrl+Shift+M 可查看本进程内存快照。

这是未签名的体验版。已完成交叉编译、静态检查和模拟数据测试，尚未完成 Windows 音频和真实在线服务的实机验收。可在 PowerShell 中运行 `Get-FileHash .\YesPlayMusic-Next-x64.exe`，与 SHA256SUMS.txt 核对。

以下为界面绘制代码的模拟预览，Windows 字体和控件可能略有不同。

![首页预览](Home.jpg)
