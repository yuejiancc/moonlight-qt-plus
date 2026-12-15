**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`)

### 中文发布说明
**Moonlight Qt Plus ${TAG}** 发布！本次更新重点修复了 Windows 精密触控板多指手势拦截，并新增悬浮菜单局内免断连动态调码率。

**本次更新亮点：**
* **修复 Windows 精密触控板多指手势拦截**：接入 Win32 原生 Raw Input HID 精密触控板接口（`0x0D / 0x05`），直接解析多指触点，在 Windows 10/11 笔记本上真正支持双指捏合缩放（`Ctrl + 滚轮`）与三指滑动（上滑 `Win+Tab`、下滑 `Win+D`、左右滑持续 `Alt+Tab`），并在手势期间抑制多余的鼠标/滚轮抖动。
* **悬浮菜单局内免断连动态调码率**：在悬浮控制面板点击码率 `<` / `>` 立即后台异步下发 `/bitrate` 实时码率调整指令（兼容 Foundation Sunshine 等支持局内热调码率的服务端）并保存配置，**不再断开重连**；若服务端不支持热调，也不会强制断流，可按需手动点 `Apply & Reconnect`。

---

### English Release Notes
**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`).

**What's new in ${TAG}:**
* **Fixed Windows Precision Touchpad Multi-Finger Gestures**: Implemented native Win32 Raw Input HID (`0x0D / 0x05`) contact parsing in `TouchpadGestureHandler`, making 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab`, `Win+D`, continuous `Alt+Tab`) work reliably on Windows 10/11 laptops while suppressing redundant OS-synthesized mouse/wheel events.
* **Live Non-Disconnecting Bitrate Adjustment**: Stepping Bitrate (`<` / `>`) in the floating Quick Control Panel now asynchronously invokes the host `/bitrate` endpoint (for compatible Sunshine/Apollo forks) and saves the preference **without disconnecting the stream**.

### Downloads / 下载
* **Windows x64 Installer (Setup)**: [MoonlightQtPlusSetup-${VERSION}.exe](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlusSetup-${VERSION}.exe)
* **Windows x64 Portable**: [MoonlightQtPlus-Portable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Portable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz)

### Installation Notes / 安装说明
* **Windows Setup**: Run `MoonlightQtPlusSetup-${VERSION}.exe` to install cleanly into `Program Files\Moonlight Qt Plus` with isolated settings and an independent Windows UpgradeCode (will not overwrite official Moonlight).
* **Windows Portable**: Extract `MoonlightQtPlus-Portable-x64-${VERSION}.zip` to any folder and run `Moonlight.exe` directly.
* **Linux**: Extract `MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz` and run `./MoonlightQtPlus` (built on Ubuntu 24.04 with Qt 6).
