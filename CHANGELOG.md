# Changelog

All notable changes to **Moonlight Qt Plus (`moonlight-qt-plus`)** are documented in this file.

## [v6.2.5] - 2026-12-17

### Fixed & Changed
- **Fixed 2-Finger Scrolling Interference on Remote Host**: Added strict 2-finger scroll vs. pinch disambiguation (`TwoFingerMode::Undecided / Scrolling / Zooming`) in `TouchpadGestureHandler`. Normal 2-finger vertical/horizontal scrolling now passes through completely untouched without being suppressed or misclassified as pinch zoom; `Ctrl + Scroll` zoom and wheel suppression only activate on deliberate opposing pinch/spread gestures.
- **Simplified Local Touchpad Gesture Setup on Windows**: Removed the registry-only auto-disable toggle (since Windows 10/11 Explorer caches 3/4-finger touchpad settings in memory and ignores `WM_SETTINGCHANGE` without restarting `explorer.exe`), while retaining the direct **Touchpad Settings (`ms-settings:devices-touchpad`)** shortcut button in Input Settings and keeping startup recovery for any prior backup.

## [v6.2.4] - 2026-12-17

### Fixed
- **Windows Precision Touchpad Gesture Forwarding (Root-Cause Fix)**:
  - Replaced asynchronous `SDL_SYSWMEVENT` `WM_INPUT` reading (where Windows immediately invalidates `HRAWINPUT` after `DefWindowProc` returns) with a **synchronous Win32 `SetWindowSubclass` hook (`TouchpadSubclassProc`)** so raw HID touchpad frames are read live before the handle expires.
  - Added a **Hybrid & Parallel Precision Touchpad HID frame assembler** tracking persistent contacts by `Contact ID` and `Tip Switch` state across multi-packet laptop touchpad reports, and tuned pinch/swipe thresholds for responsive 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab`, `Win+D`, continuous `Alt+Tab`).
  - Automatically enables `forwardTouchpadGestures` when `disableLocalTouchpadGestures` / `Lock Pad` is enabled so users do not miss forwarding when suppressing local Windows gestures.

## [v6.2.3] - 2026-12-17

### Added
- **One-Click Disable Local Windows 3/4-Finger Touchpad Gestures (`disableLocalTouchpadGestures`)**:
  - Automatically backs up current `HKCU\Software\Microsoft\Windows\CurrentVersion\PrecisionTouchPad` 3/4-finger gesture values (no admin/UAC required), disables them during streaming, and restores them automatically on stream exit (plus crash-safe auto-recovery on next startup).
  - Added quick toggle button (**Lock Pad / Pad Locked**) inside the in-stream floating Quick Control Panel and a **Touchpad Settings** (`ms-settings:devices-touchpad`) shortcut button in Input Settings.

## [v6.2.2] - 2026-12-15

### Fixed & Improved
- **Windows Precision Touchpad Gesture Capture**: Implemented native Win32 Raw Input HID (`HID_USAGE_PAGE_DIGITIZER` / `HID_USAGE_DIGITIZER_TOUCH_PAD`) parsing in `TouchpadGestureHandler` so 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab`, `Win+D`, continuous `Alt+Tab`) work reliably on Windows 10/11 laptops without relying on SDL touch fallback. Also suppresses redundant OS-synthesized mouse/wheel events during active multi-finger gestures.
- **Live Non-Disconnecting Bitrate Adjustment**: Adjusting Bitrate (`<` / `>`) in the floating Quick Control Panel now sends an asynchronous live `/bitrate` update to compatible hosts (Foundation Sunshine / Moonlight V+ compatible hosts) and saves preferences immediately **without disconnecting or reconnecting the stream**.

## [v6.2.1] - 2026-12-15

Initial stable release of **Moonlight Qt Plus** (`6.2.1 (based on Moonlight 6.2.0)`).

### Added
- **Moonlight V+ Style Top Compact Status Bar**: Top-center frosted pill overlay displaying `Resolution@FPS`, `Codec/HDR`, `Rx/Rd FPS`, packet drop `%`, live `MB/s` bandwidth, `RTT ± jitter`, decode & host latency, and battery/volume (toggleable in Settings and via Quick Menu `Stats HUD` / `Ctrl+Alt+Shift+S`).
- **Draggable Floating Action Ball (`M+`) & Frosted Quick Control Panel**:
  - Freely drag the floating ball or panel header anywhere on screen across D3D11, DXVA2, Vulkan (libplacebo), SDL, and EGL renderers.
  - Live **Stream Settings** controls for Resolution, Refresh Rate (`30–240 FPS`), Bitrate (`2–500 Mbps`), HDR, and YUV 4:4:4 with one-click **Apply & Reconnect** (seamlessly resumes the active host app).
  - Interactive `0%–200%` audio volume slider, mute toggle, 2×2 quick toggles (`Stats HUD`, `Mouse Mode`, `Fullscreen`, `Input Grab`), one-click host shortcuts (`Win+D`, `Alt+Tab`, `Paste Text`), and `Disconnect` / `Quit Host App`.
  - Automatic mouse capture release when opening the panel in relative mode, and automatic restoration on close.
- **Touchpad Multi-Finger Gesture Forwarding** (Input Settings, opt-in `forwardTouchpadGestures`):
  - 2-finger pinch zoom (`SDL_MULTIGESTURE` → `Ctrl + Scroll` pulses).
  - 3-finger swipes (`Up`: `Win+Tab` Task View, `Down`: `Win+D` Show Desktop, `Left/Right`: continuous `Alt+Tab` window switching).
  - Strict injected-modifier tracking and forced release on focus loss, finger lift, and teardown to prevent stuck keys.
- **Streaming Profiles & Quick Presets**: Save/load/delete custom profiles, bind profiles per host, and apply 4 built-in presets (`LAN 4K 120Hz HDR`, `WAN Low Latency`, `Remote Office 4:4:4`, `Competitive 144Hz`).
- **Customizable Hotkeys & Independent Audio**: Customize hotkey modifier (`Ctrl+Alt+Shift`, `Ctrl+Alt`, `Alt+Shift`) and per-action keys; independent `0%–200%` stream volume gain, mute toggle, and SDL audio output device selection.
- **App Library & UI Enhancements**: Real-time app search filter, favorite pinning (`★`), per-host profile selector, Apollo / Sunshine virtual display request (`virtualDisplay=1`), toggleable bottom-right `Moonlight Plus` floating badge, and full Chinese localization for all Plus UI elements.
- **Side-by-Side Coexistence with Official Moonlight**: Isolated `Moonlight Qt Plus` QSettings storage, standalone Windows WiX `UpgradeCode` GUIDs and install directory, independent macOS `CFBundleIdentifier`, and GitHub Actions CI/Release workflow.
