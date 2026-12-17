**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`)

### 中文发布说明
**Moonlight Qt Plus ${TAG}** 发布！本次更新新增**一键禁用本地 Windows 触控板三指/四指系统手势**开关（免管理员权限，退出自动恢复，异常崩溃重启自恢复）。

**本次更新亮点：**
* **一键禁用本地三指/四指触控板系统手势**：在“输入设置”中新增开关，同时在串流悬浮控制面板新增 **`Lock Pad` / `Pad Locked`** 实时切换按钮。开启后自动备份当前 `HKCU\...\PrecisionTouchPad` 原始设置并临时禁用本地三指/四指系统手势（避免串流时本地 Windows 抢先响应任务视图/切窗口），退出串流自动还原；即使发生异常崩溃，下次启动也会自动恢复原设置。
* **一键跳转 Windows 触摸板设置**：在输入设置开关旁新增“打开系统触摸板设置”快捷按钮（`ms-settings:devices-touchpad`）作为兜底。

---

### English Release Notes
**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`).

**What's new in ${TAG}:**
* **One-Click Disable Local Windows 3/4-Finger Touchpad Gestures**: Added an opt-in switch in Input Settings and a live **`Lock Pad`** toggle pill in the in-stream Quick Control Panel. Automatically backs up and disables `HKCU\...\PrecisionTouchPad` 3/4-finger gestures (no UAC/admin required) while streaming, automatically restores them when streaming ends, and performs crash-safe recovery on next launch.
* **Touchpad Settings Shortcut**: Added a direct `ms-settings:devices-touchpad` button in Input Settings.

### Downloads / 下载
* **Windows x64 Installer (Setup)**: [MoonlightQtPlusSetup-${VERSION}.exe](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlusSetup-${VERSION}.exe)
* **Windows x64 Portable**: [MoonlightQtPlus-Portable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Portable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz)

### Installation Notes / 安装说明
* **Windows Setup**: Run `MoonlightQtPlusSetup-${VERSION}.exe` to install cleanly into `Program Files\Moonlight Qt Plus` with isolated settings and an independent Windows UpgradeCode (will not overwrite official Moonlight).
* **Windows Portable**: Extract `MoonlightQtPlus-Portable-x64-${VERSION}.zip` to any folder and run `Moonlight.exe` directly.
* **Linux**: Extract `MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz` and run `./MoonlightQtPlus` (built on Ubuntu 24.04 with Qt 6).
