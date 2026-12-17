**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`)

### 中文发布说明
**Moonlight Qt Plus ${TAG}** 发布！本次更新**修复了双指上下滚动在被控端失效的问题**，并清理了 Windows 下无法静默生效的本地手势注册表开关。

**本次修复与改进：**
* **修复被控端双指滚动失效**：在 `TouchpadGestureHandler` 中新增**双指滚动与双指捏合意图区分机制**（`Scrolling` vs `Zooming`）。普通双指上下/左右滑动不再被误判为捏合或屏蔽滚轮，完全保持原汁原味的远端滚动体验；仅在明确的张开/捏合手势时才触发 `Ctrl + 滚轮` 缩放。
* **简化本地触控板手势配置**：因 Windows 10/11 的 `explorer.exe` 会在内存中缓存三指/四指手势设置（仅修改注册表不会立即生效），移除了无效的自动改注册表开关及悬浮窗 `Lock Pad` 按钮，保留「打开系统触摸板设置」一键直达按钮（在系统设置中将三指/四指手势设为「无」即可立即生效），同时保留启动自动恢复逻辑以兼容旧版本备份。

---

### English Release Notes
**Moonlight Qt Plus ${TAG}** (`${VERSION} (based on Moonlight 6.2.0)`).

**What's fixed in ${TAG}:**
* **Fixed 2-Finger Scrolling on Remote Host**: Added strict 2-finger scroll vs. pinch zoom disambiguation (`Scrolling` vs. `Zooming`) in `TouchpadGestureHandler`. Normal 2-finger vertical/horizontal scrolling now passes through completely untouched; `Ctrl + Scroll` zoom and wheel suppression only trigger on deliberate pinch/spread motion.
* **Cleaned Up Windows Local Touchpad Settings UI**: Removed the registry-only local gesture lock toggle (since Windows 10/11 Explorer caches 3/4-finger settings in memory and ignores `WM_SETTINGCHANGE`), keeping the one-click **Touchpad Settings** (`ms-settings:devices-touchpad`) shortcut button in Input Settings and startup backup recovery.

### Downloads / 下载
* **Windows x64 Installer (Setup)**: [MoonlightQtPlusSetup-${VERSION}.exe](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlusSetup-${VERSION}.exe)
* **Windows x64 Portable**: [MoonlightQtPlus-Portable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Portable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz)

### Installation Notes / 安装说明
* **Windows Setup**: Run `MoonlightQtPlusSetup-${VERSION}.exe` to install cleanly into `Program Files\Moonlight Qt Plus` with isolated settings and an independent Windows UpgradeCode (will not overwrite official Moonlight).
* **Windows Portable**: Extract `MoonlightQtPlus-Portable-x64-${VERSION}.zip` to any folder and run `Moonlight.exe` directly.
* **Linux**: Extract `MoonlightQtPlus-Linux-x64-${VERSION}.tar.gz` and run `./MoonlightQtPlus` (built on Ubuntu 24.04 with Qt 6).
