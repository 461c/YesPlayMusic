# YesPlayMusic Next · Windows 预览版 0.2

[下载 64 位便携版](https://github.com/461c/YesPlayMusic/raw/refs/heads/Win64-Next/YesPlayMusic-Next-x64.exe) · [校验值与界面预览](https://github.com/461c/YesPlayMusic/tree/Win64-Next) · [本地播放 MVP](https://github.com/461c/YesPlayMusic/tree/8a4582d7fde798973040547e624812da544fb198)

使用 C、Win32 和 Windows Media Foundation 的实验分支。双击 EXE 即可启动，无需安装 Electron、Node.js 或 WebView。Windows 10/11 x64 需要媒体功能组件。文件格式和播放能力取决于系统解码器。EXE 未签名，尚未在 Windows 实机和真实网易云服务上验收。

## 开始听歌

- 在首页点击“导入文件夹”或拖入音频和文件夹。导入会更新曲库并替换当前播放队列，最多保留 5,000 首。识别“歌手 - 歌名”文件名、部分 MP3 ID3 标签、MP3 和 FLAC 内嵌封面、同目录 cover.jpg、folder.jpg、cover.png 和 front.jpg。仅在播放时解析大小受限的标签。
- 在搜索框输入歌曲或歌手，回车进行在线搜索。也可粘贴含 id 的网易云歌曲或歌单链接，输入“歌单:3778678”或“歌曲:歌曲ID”。搜索最多 60 条，歌单读取接口返回的前 300 首，可能少于完整歌单。
- 音乐库页面输入文字会即时筛选，按回车默认在线搜索。全局输入“本地:关键词”可直接进入本地曲库筛选。在线列表开始播放时会将该列表元数据加入曲库，不下载整首音频。
- 点击心形保存到本机喜欢列表。右键曲目可立即播放、排到下一首、追加至队尾，或从当前队列移除非当前项。喜欢和历史不会修改网易云账号。
- 点击封面或“词”打开歌词页。支持在线歌词、同名 LRC 及点击歌词定位。设置可切换明暗主题、查看内存、清理缺失路径和收至托盘。关闭主窗口会退出，最小化或收至托盘后继续播放。

## 音乐源与隐私

默认使用网易云公开接口，搜索、榜单和在线播放需要网络。服务端可能变更或限制访问，曲目可能受地区、权益和格式限制。本版未集成登录、账号同步、离线音频下载或内置的 Node.js 服务。不会导入原版 Cookie 或会员凭证。

若已有兼容网易云 API，可在设置中切换到本地 API，默认连接 127.0.0.1:10754。可在 %LOCALAPPDATA%\\YesPlayMusicNext\\settings.ini 中配置回环端口和可选 realIP，重启后生效。realIP 仅传给本地 API，空值时省略。在线音频和封面仍从网易云域名加载。

```ini
[api]
port=10754
realIP=
```

曲库、最近播放、喜欢、队列、音量、主题和播放进度保存在同目录 library.v2 中，包含本地文件路径。请避免同时打开多个实例。重新打开默认暂停，点击播放后恢复位置。不会改写原版文件或缓存。

## 快捷键

| 按键 | 操作 |
| --- | --- |
| Ctrl+O / Ctrl+Shift+O | 文件 / 文件夹 |
| Ctrl+F / Esc | 搜索 / 退出输入或返回 |
| 空格 / Page Up / Page Down | 播放暂停 / 上一首 / 下一首 |
| 左右键 / 上下键 | 前后 5 秒 / 音量 |
| Ctrl+D / Ctrl+L / Ctrl+T | 喜欢 / 歌词 / 主题 |
| Ctrl+M / Ctrl+Shift+M | 托盘 / 内存快照 |

焦点在搜索框时先按 Esc。使用 Windows 媒体键时，系统需将媒体命令路由至本窗口。

## 构建与验证

源码在 native-next 目录。根目录旧版 Electron 工程仅供迁移参考，不参与原生版构建。

在 Linux x86-64 环境使用 GCC 14、libLLVM 19、支持 i386pep 的 GNU binutils 2.44 和 Python 3 运行以下命令。

```sh
cd native-next
sh check.sh
```

测试使用模拟的音频、数据和文件接口，覆盖播放状态、JSON、LRC、封面格式、筛选和持久化。交叉构建使用 GCC 的 Microsoft x64 ABI、LLVM 汇编和 GNU ld 链接。脚本检查 GUI 子系统和导入符号。常规 MinGW-w64 构建可在 MSYS2 x64 终端中使用以下命令。

```sh
gcc -std=c11 -Os -ffreestanding -fno-builtin -nostdlib -mwindows -Wl,-e,start -s main.c -o YesPlayMusic-Next-x64.exe -lcomdlg32 -lshell32 -lshlwapi -lole32 -lgdi32 -lgdiplus -luser32 -lkernel32 -ldwmapi -lwinhttp
```

Windows 实机验收建议用本地 MP3 和已知可播放的线上曲目分别验证。对照冷启动、连续切换 30 首和托盘播放五分钟后的内存快照，区分工作集与专用提交量。峰值工作集不会随资源释放下降。
