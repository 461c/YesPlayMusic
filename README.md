# YesPlayMusic Next · Windows MVP

[下载便携版 EXE](https://github.com/461c/YesPlayMusic/raw/refs/heads/Win64-Next/YesPlayMusic-Next-x64.exe) · [校验信息](https://github.com/461c/YesPlayMusic/tree/Win64-Next)

这是独立的 Windows x64 本地播放原型。双击打开，选择一首或多首歌曲，也可将本地音频文件拖进窗口。无需安装，不读取旧版账号或缓存。Windows N 版需要媒体功能包。文件格式取决于系统解码器，建议先试 MP3 和 WAV。

- 空格播放或暂停，Ctrl+O 打开文件，Page Up / Page Down 切歌。
- 左右键跳转 5 秒，上下键调节音量。也可以拖动进度条和音量条。
- 点击队列歌曲切换，滚轮浏览。新选文件替换队列，最多 512 首，播完后循环。
- 最小化继续播放，关闭窗口退出。暂不支持在线曲库、歌词、托盘和队列持久化。

## 实现与测试

本阶段用 C、Win32 GDI 和 Media Foundation MFPlay 测量无 WebView 的播放基线。入口在 native-next/main.c，音频接口在 audio.h。仓库中的 Electron 项目仅作迁移参考，不参与该 EXE 的构建。

在 Windows 10/11 x64 的 MSYS2 MinGW x64 终端中进入 native-next，使用以下命令构建。

```sh
gcc -std=c11 -Os -ffreestanding -fno-builtin -nostdlib -mwindows -Wl,-e,start -s main.c -o YesPlayMusic-Next-x64.exe -lcomdlg32 -lshell32 -lole32 -lgdi32 -luser32 -lkernel32
```

本次发布使用 Linux x86-64 交叉构建，环境为 GCC 14、libLLVM 19、支持 i386pep 的 GNU binutils 2.44 和 Python 3。在 native-next 目录运行以下命令。

```sh
gcc -O2 -fshort-wchar -ffunction-sections -fdata-sections -Wl,--gc-sections test.c -o test
./test
python3 build.py
sha256sum YesPlayMusic-Next-x64.exe
```

交叉构建通过 GCC 生成 Microsoft x64 ABI 汇编，LLVM 输出 COFF，GNU ld 链接 PE。测试使用模拟音频后端，仅验证状态逻辑。发布文件未签名，尚未在 Windows 验证实际音频输出。实测时可分别记录冷启动、连续切换 30 首以及最小化 5 分钟后的专用工作集。
