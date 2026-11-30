

## Win64 自动构建

每次向 `master` 提交修改，都会自动构建 Windows 64 位 NSIS Setup 安装包，并保存到 [`win64` 分支](https://github.com/461c/YesPlayMusic/tree/win64)。

- [下载最新 Win64 Setup](https://github.com/461c/YesPlayMusic/raw/refs/heads/win64/YesPlayMusic-Setup-x64.exe)
- [查看构建状态和备用下载产物](https://github.com/461c/YesPlayMusic/actions/workflows/win64.yml)
- 安装包对应的源代码提交、构建时间和 SHA256 校验值记录在 `win64` 分支的 `build-info.json` 中。

源码修改直接提交 `master`；`win64` 分支只存放构建产物。也可在 Actions 页面手动运行 **Win64 Setup**。

## 安卓平板版

[下载安卓 APK](https://github.com/461c/YesPlayMusic/raw/refs/heads/android/YesPlayMusic-Android-Tablet.apk) · [安卓构建状态](https://github.com/461c/YesPlayMusic/actions/workflows/android.yml) · [安装及接口配置说明](android/INSTALL.md)

支持 Android 7.0 及以上，使用原生 Media3/ExoPlayer 前台媒体服务实现后台音乐播放、锁屏和耳机控制。安卓界面默认减少动态效果，退到后台暂停界面计时器；音频播放和队列切歌独立运行。首次启动需要填写平板可以访问的兼容网易云音乐 API 服务地址，安卓 APK 不包含桌面版的 Electron/Node.js 服务。
