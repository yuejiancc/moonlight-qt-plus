**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`)

### 中文发布说明
**Moonlight Qt Plus ${TAG}** 发布！本次更新**彻底修复了 Windows 精确式触控板（Precision Touchpad）多指手势无法传递至被控端的底层问题**。

**本次修复与改进：**
* **修复 Windows `WM_INPUT` 句柄失效问题**：此前通过 `SDL_SYSWMEVENT` 异步读取 `HRAWINPUT` 时，句柄已在 `DefWindowProc` 返回后被系统释放导致读取失败。现改为通过 Win32 **`SetWindowSubclass` 同步拦截 `WM_INPUT`**，实时解析原生 HID 触控板数据。
* **兼容 Hybrid 多包模式精密触控板**：新增基于 `Contact ID` 与 `Tip Switch` 的多指帧重组逻辑，完整支持笔记本触控板分包上报的双指/三指触点，优化捏合缩放（`Ctrl + 滚轮`）与三指滑动（`Win+Tab`、`Win+D`、连续 `Alt+Tab`）灵敏度。
* **禁用本地手势自动联动转发**：开启“一键禁用本地三指/四指触控板系统手势”或悬浮窗 **`Lock Pad`** 按钮时，自动开启“转发触控板手势至远程主机”，避免漏开导致手势无响应。

---

### English Release Notes
**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`).

**What's fixed in ${TAG}:**
* **Root-Cause Fix for Windows Precision Touchpad Gesture Forwarding**: Replaced asynchronous `SDL_SYSWMEVENT` `WM_INPUT` handling (where `HRAWINPUT` becomes invalid once `DefWindowProc` returns) with a **synchronous Win32 `SetWindowSubclass` hook** to read live HID touchpad reports reliably.
* **Hybrid Multi-Packet Precision Touchpad Support**: Added persistent contact tracking (`Contact ID` + `Tip Switch`) and multi-packet logical frame assembly for Windows 10/11 laptops, plus tuned thresholds for 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab`, `Win+D`, continuous `Alt+Tab`).
* **Auto-Link `Lock Pad` with Gesture Forwarding**: Enabling `Disable local Windows 3/4-finger touchpad gestures` (or `Lock Pad` in the Quick Control Panel) now automatically enables touchpad gesture forwarding.

### Downloads / 下载
* **Windows x64 Installer (Setup)**: [MoonlightQtPlusSetup-${VERSION}.exe](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlusSetup-${VERSION}.exe)
* **Windows x64 Portable**: [MoonlightQtPlus-Portable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Portable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz)

### Installation Notes / 安装说明
* **Windows Setup**: Run `MoonlightQtPlusSetup-${VERSION}.exe` to install cleanly into `Program Files\Moonlight Qt Plus` with isolated settings and an independent Windows UpgradeCode (will not overwrite official Moonlight).
* **Windows Portable**: Extract `MoonlightQtPlus-Portable-x64-${VERSION}.zip` to any folder and run `Moonlight.exe` directly.
* **Linux**: Extract `MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz` and run `./MoonlightQtPlus` (built on Ubuntu 24.04 with Qt 6).
