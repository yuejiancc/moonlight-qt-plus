**Moonlight Plus ${TAG}** (based on upstream Moonlight PC v6.2.0)

New features:
* Added **Touchpad Multi-Finger Gesture Forwarding** (`forwardTouchpadGestures`, optional in Input Settings): 2-finger pinch zoom (`Ctrl + Scroll`) and 3-finger swipes (`Win+Tab` Task View, `Win+D` Show Desktop, continuous `Alt+Tab` window switching) with stuck-key modifier protection
* Added **Moonlight V+ style Top Compact Status Bar** (top-center frosted pill displaying `Resolution@FPS`, `Codec/HDR`, `Rx/Rd FPS`, packet drop `%`, live `MB/s` bandwidth, `RTT ± jitter`, decode & host processing latency, and battery/volume — toggleable in Settings & Quick Menu `Stats HUD`)
* Added bottom-right **Moonlight Plus** floating version badge in main UI (toggleable in Settings) and full Chinese localization for all Moonlight Plus settings & App Library enhancements
* Added **draggable Floating Action Ball (`M+`)** and **draggable frosted dark-glass Quick Control Panel** in-stream (drag ball or panel header anywhere on screen, with full mouse click/hover/drag support, keyboard & gamepad navigation, and auto mouse-capture release/restore)
* Added interactive in-panel **Stream Settings** (`Resolution`, `Refresh Rate / FPS`, `Bitrate`, `HDR`, `YUV 4:4:4`) with one-click **Apply & Reconnect** to seamlessly resume the current app with the new stream parameters
* Added interactive in-panel **Audio Volume Slider (`0%–200%`)**, Mute pill button, 2×2 quick toggles (`Stats HUD`, `Mouse Mode`, `Fullscreen`, `Input Grab`), one-click host shortcuts (`Win+D`, `Alt+Tab`, `Paste Text`), and `Disconnect` / `Quit Host App` buttons
* Added Streaming Profiles & one-click Quick Presets (`LAN 4K 120Hz HDR`, `WAN Low Latency`, `Remote Office 4:4:4`, `Competitive 144Hz`) with per-host profile binding
* Added customizable in-stream hotkey modifier (`Ctrl+Alt+Shift`, `Ctrl+Alt`, `Alt+Shift`) and per-action key bindings
* Added independent stream audio volume control (`0%–200%` with gain), quick mute toggle, and SDL audio output device selection
* Added enhanced Performance HUD showing real-time audio state & quick menu hint, plus a semi-transparent dark backdrop panel for high readability across all renderers
* Added App Library search filter, favorite pinning (`★`), and per-host profile selector in the app view header
* Added Apollo / Sunshine virtual display request option (`virtualDisplay=1`)

Downloads:
* **Windows x64 Portable**: [MoonlightPlusPortable-x64-${VERSION}.zip](https://github.com/${REPO}/releases/download/${TAG}/MoonlightPlusPortable-x64-${VERSION}.zip)
* **Linux x64**: [MoonlightPlus-Linux-x64-${VERSION}.tar.gz](https://github.com/${REPO}/releases/download/${TAG}/MoonlightPlus-Linux-x64-${VERSION}.tar.gz)

Notes:
* This is a **beta pre-release** build for testing. Extract `MoonlightPlusPortable-x64-${VERSION}.zip` and run `Moonlight.exe` directly.
