**Moonlight Qt Plus ${TAG}** (`6.2.1 (based on Moonlight 6.2.0)`)

### 中文发布说明
**Moonlight Qt Plus** 首个正式版 `v6.2.1` 发布！本版本基于上游 `moonlight-stream/moonlight-qt` (`v6.2.0`) 二次开发，采用独立配置存储与安装器 GUID，可与官方原版 Moonlight 共存而不互相覆盖。

**核心新增特性：**
* **Moonlight V+ 风格顶部居中紧凑状态栏**：单行毛玻璃胶囊实时显示 `分辨率@FPS`、`编码/HDR`、`Rx/Rd FPS`、丢包率、`MB/s` 实时带宽、`延迟 ± 抖动`、解码/主机耗时与电量/音量（可在设置页及悬浮窗 `Stats HUD` 随时开关）。
* **可拖动悬浮球 (`M+`) 与毛玻璃快捷控制面板**：支持鼠标自由拖动悬浮球与面板标题栏，面板内直接调节**分辨率、刷新率（30–240 FPS）、码率（2–500 Mbps）、HDR、YUV 4:4:4** 并一键 **Apply & Reconnect** 原地无缝重连；内置 `0%–200%` 音量滑块、静音、2×2 快捷开关与主机组合键（`Win+D` / `Alt+Tab` / `Paste Text`）。
* **触控板多指手势转发**（输入设置中可勾选开启）：支持双指捏合缩放（`Ctrl + 滚轮`）与三指滑动（上滑 `Win+Tab`、下滑 `Win+D`、左右滑持续 `Alt+Tab` 切窗口），内置全路径防卡键保护。
* **多配置方案、一键预设与主机独立绑定**：内置 4 套常用场景预设，支持保存自定义配置方案并按主机自动加载。
* **自定义快捷键、独立音量与音频输出设备选择**：支持切换热键修饰键前缀、自定义各功能热键、独立调节串流音量及指定 SDL 音频输出设备。
* **应用库增强与完整中文界面**：支持应用实时搜索、收藏置顶（`★`）、Apollo/Sunshine 虚拟屏请求（`virtualDisplay=1`）、右下角可关闭的 Plus 悬浮标，以及全部 Plus 设置的中文界面。

---

### English Release Notes
Initial release of **Moonlight Qt Plus ${TAG}** (`6.2.1 (based on Moonlight 6.2.0)`). Uses isolated `Moonlight Qt Plus` settings and standalone Windows installer GUIDs so it coexists cleanly with official Moonlight.

**New features:**
* **Moonlight V+ style Top Compact Status Bar** (top-center frosted pill displaying `Resolution@FPS`, `Codec/HDR`, `Rx/Rd FPS`, packet drop `%`, live `MB/s` bandwidth, `RTT ± jitter`, decode & host latency, and battery/volume — toggleable in Settings & Quick Menu `Stats HUD`)
* **Draggable Floating Action Ball (`M+`) & Frosted Quick Control Panel** with live **Stream Settings** (`Resolution`, `Refresh Rate / FPS`, `Bitrate`, `HDR`, `YUV 4:4:4`) + one-click **Apply & Reconnect**, interactive `0%–200%` audio volume slider, mute toggle, 2×2 quick toggles, and host shortcuts (`Win+D`, `Alt+Tab`, `Paste Text`)
* **Touchpad Multi-Finger Gesture Forwarding** (`forwardTouchpadGestures`, opt-in in Input Settings): 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab`, `Win+D`, continuous `Alt+Tab`) with strict stuck-key modifier protection
* **Streaming Profiles & Quick Presets** (`LAN 4K 120Hz HDR`, `WAN Low Latency`, `Remote Office 4:4:4`, `Competitive 144Hz`) with per-host profile binding
* **Customizable Hotkeys, Independent Audio Volume (`0%–200%`) & Output Device Selection**
* **App Library Search, Favorite Pinning (`★`), Apollo Virtual Display (`virtualDisplay=1`), Toggleable Corner Badge & Chinese UI Localization**

### Downloads / 下载
* **Windows x64 Installer (Setup)**: [MoonlightQtPlusSetup-${VERSION}.exe](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlusSetup-${VERSION}.exe)
* **Windows x64 Portable**: [MoonlightQtPlus-Portable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Portable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz)

### Installation Notes / 安装说明
* **Windows Setup**: Run `MoonlightQtPlusSetup-${VERSION}.exe` to install cleanly into `Program Files\Moonlight Qt Plus` with isolated settings and an independent Windows UpgradeCode (will not overwrite official Moonlight).
* **Windows Portable**: Extract `MoonlightQtPlus-Portable-x64-${VERSION}.zip` to any folder and run `Moonlight.exe` directly.
* **Linux**: Extract `MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz` and run `./MoonlightQtPlus` (built on Ubuntu 24.04 with Qt 6).
