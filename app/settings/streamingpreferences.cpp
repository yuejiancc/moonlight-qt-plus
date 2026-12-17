#include "streamingpreferences.h"
#include "utils.h"
#include "SDL_compat.h"

#include <QSettings>
#include <QTranslator>
#include <QCoreApplication>
#include <QLocale>
#include <QReadWriteLock>
#include <QtMath>
#include <QStringList>
#include <QDesktopServices>
#include <QUrl>

#include <QtDebug>

#define SER_STREAMSETTINGS "streamsettings"
#define SER_WIDTH "width"
#define SER_HEIGHT "height"
#define SER_FPS "fps"
#define SER_BITRATE "bitrate"
#define SER_UNLOCK_BITRATE "unlockbitrate"
#define SER_AUTOADJUSTBITRATE "autoadjustbitrate"
#define SER_FULLSCREEN "fullscreen"
#define SER_VSYNC "vsync"
#define SER_GAMEOPTS "gameopts"
#define SER_HOSTAUDIO "hostaudio"
#define SER_MULTICONT "multicontroller"
#define SER_AUDIOCFG "audiocfg"
#define SER_VIDEOCFG "videocfg"
#define SER_HDR "hdr"
#define SER_YUV444 "yuv444"
#define SER_VIDEODEC "videodec"
#define SER_WINDOWMODE "windowmode"
#define SER_MDNS "mdns"
#define SER_QUITAPPAFTER "quitAppAfter"
#define SER_ABSMOUSEMODE "mouseacceleration"
#define SER_ABSTOUCHMODE "abstouchmode"
#define SER_STARTWINDOWED "startwindowed"
#define SER_FRAMEPACING "framepacing"
#define SER_CONNWARNINGS "connwarnings"
#define SER_CONFWARNINGS "confwarnings"
#define SER_UIDISPLAYMODE "uidisplaymode"
#define SER_RICHPRESENCE "richpresence"
#define SER_GAMEPADMOUSE "gamepadmouse"
#define SER_DEFAULTVER "defaultver"
#define SER_PACKETSIZE "packetsize"
#define SER_DETECTNETBLOCKING "detectnetblocking"
#define SER_SHOWPERFOVERLAY "showperfoverlay"
#define SER_SWAPMOUSEBUTTONS "swapmousebuttons"
#define SER_MUTEONFOCUSLOSS "muteonfocusloss"
#define SER_BACKGROUNDGAMEPAD "backgroundgamepad"
#define SER_REVERSESCROLL "reversescroll"
#define SER_SWAPFACEBUTTONS "swapfacebuttons"
#define SER_CAPTURESYSKEYS "capturesyskeys"
#define SER_KEEPAWAKE "keepawake"
#define SER_LANGUAGE "language"
#define SER_RENDERER "renderer"
#define SER_AUDIOVOLUME "audiovolume"
#define SER_AUDIOMUTED "audiomuted"
#define SER_AUDIODEVICE "audiodevice"
#define SER_ENHANCEDPERFOVERLAY "enhancedperfoverlay"
#define SER_TOPSTATUSBAR "topstatusbar"
#define SER_SHOWFLOATINGBALL "showfloatingball"
#define SER_SHOWPLUSBADGE "showplusbadge"
#define SER_FORWARDTOUCHPADGESTURES "forwardtouchpadgestures"
#define SER_DISABLELOCALTOUCHPADGESTURES "disablelocaltouchpadgestures"
#define SER_REQUESTVIRTUALDISPLAY "requestvirtualdisplay"
#define SER_HOTKEYMODIFIER "hotkeymodifier"
#define SER_HK_QUICKMENU "hk_quickmenu"
#define SER_HK_TOGGLEMUTE "hk_togglemute"
#define SER_HK_VOLUMEUP "hk_volumeup"
#define SER_HK_VOLUMEDOWN "hk_volumedown"
#define SER_HK_SCREENSHOT "hk_screenshot"
#define SER_HK_QUIT "hk_quit"
#define SER_HK_FULLSCREEN "hk_fullscreen"
#define SER_HK_STATS "hk_stats"
#define SER_HK_MOUSEMODE "hk_mousemode"
#define SER_HK_PASTE "hk_paste"
#define SER_ACTIVEPROFILE "activeprofile"
#define SER_PROFILES_GROUP "profiles"
#define SER_HOSTPROFILES_GROUP "hostprofiles"

#define CURRENT_DEFAULT_VER 2

static StreamingPreferences* s_GlobalPrefs;

Q_GLOBAL_STATIC(QReadWriteLock, s_GlobalPrefsLock)

StreamingPreferences::StreamingPreferences(QQmlEngine *qmlEngine)
    : m_QmlEngine(qmlEngine)
{
    reload();
}

StreamingPreferences* StreamingPreferences::get(QQmlEngine *qmlEngine)
{
    {
        QReadLocker readGuard(s_GlobalPrefsLock);

        // If we have a preference object and it's associated with a QML engine or
        // if the caller didn't specify a QML engine, return the existing object.
        if (s_GlobalPrefs && (s_GlobalPrefs->m_QmlEngine || !qmlEngine)) {
            // The lifetime logic here relies on the QML engine also being a singleton.
            Q_ASSERT(!qmlEngine || s_GlobalPrefs->m_QmlEngine == qmlEngine);
            return s_GlobalPrefs;
        }
    }

    {
        QWriteLocker writeGuard(s_GlobalPrefsLock);

        // If we already have an preference object but the QML engine is now available,
        // associate the QML engine with the preferences.
        if (s_GlobalPrefs) {
            if (!s_GlobalPrefs->m_QmlEngine) {
                s_GlobalPrefs->m_QmlEngine = qmlEngine;
            }
            else {
                // We could reach this codepath if another thread raced with us
                // and created the object while we were outside the pref lock.
                Q_ASSERT(!qmlEngine || s_GlobalPrefs->m_QmlEngine == qmlEngine);
            }
        }
        else {
            s_GlobalPrefs = new StreamingPreferences(qmlEngine);
        }

        return s_GlobalPrefs;
    }
}

void StreamingPreferences::reload()
{
    QSettings settings;
    loadFromSettings(settings);
}

void StreamingPreferences::loadFromSettings(QSettings& settings)
{
    int defaultVer = settings.value(SER_DEFAULTVER, 0).toInt();

#ifdef Q_OS_DARWIN
    recommendedFullScreenMode = WindowMode::WM_FULLSCREEN_DESKTOP;
#else
    // Wayland doesn't support modesetting, so use fullscreen desktop mode
    // unless we have a slow GPU (which can take advantage of wp_viewporter
    // to reduce GPU load with lower resolution video streams).
    if (WMUtils::isRunningWayland() && !WMUtils::isGpuSlow()) {
        recommendedFullScreenMode = WindowMode::WM_FULLSCREEN_DESKTOP;
    }
    else {
        recommendedFullScreenMode = WindowMode::WM_FULLSCREEN;
    }
#endif

    width = settings.value(SER_WIDTH, 1920).toInt();
    height = settings.value(SER_HEIGHT, 1080).toInt();
    fps = settings.value(SER_FPS, 60).toInt();
    enableYUV444 = settings.value(SER_YUV444, false).toBool();
    bitrateKbps = settings.value(SER_BITRATE, getDefaultBitrate(width, height, fps, enableYUV444)).toInt();
    unlockBitrate = settings.value(SER_UNLOCK_BITRATE, false).toBool();
    autoAdjustBitrate = settings.value(SER_AUTOADJUSTBITRATE, true).toBool();
    enableVsync = settings.value(SER_VSYNC, true).toBool();
    gameOptimizations = settings.value(SER_GAMEOPTS, true).toBool();
    playAudioOnHost = settings.value(SER_HOSTAUDIO, false).toBool();
    multiController = settings.value(SER_MULTICONT, true).toBool();
    enableMdns = settings.value(SER_MDNS, true).toBool();
    quitAppAfter = settings.value(SER_QUITAPPAFTER, false).toBool();
    absoluteMouseMode = settings.value(SER_ABSMOUSEMODE, false).toBool();
    absoluteTouchMode = settings.value(SER_ABSTOUCHMODE, true).toBool();
    framePacing = settings.value(SER_FRAMEPACING, false).toBool();
    connectionWarnings = settings.value(SER_CONNWARNINGS, true).toBool();
    configurationWarnings = settings.value(SER_CONFWARNINGS, true).toBool();
    richPresence = settings.value(SER_RICHPRESENCE, true).toBool();
    gamepadMouse = settings.value(SER_GAMEPADMOUSE, true).toBool();
    detectNetworkBlocking = settings.value(SER_DETECTNETBLOCKING, true).toBool();
    showPerformanceOverlay = settings.value(SER_SHOWPERFOVERLAY, false).toBool();
    packetSize = settings.value(SER_PACKETSIZE, 0).toInt();
    swapMouseButtons = settings.value(SER_SWAPMOUSEBUTTONS, false).toBool();
    muteOnFocusLoss = settings.value(SER_MUTEONFOCUSLOSS, false).toBool();
    backgroundGamepad = settings.value(SER_BACKGROUNDGAMEPAD, false).toBool();
    reverseScrollDirection = settings.value(SER_REVERSESCROLL, false).toBool();
    swapFaceButtons = settings.value(SER_SWAPFACEBUTTONS, false).toBool();
    keepAwake = settings.value(SER_KEEPAWAKE, true).toBool();
    enableHdr = settings.value(SER_HDR, false).toBool();
    captureSysKeysMode = static_cast<CaptureSysKeysMode>(settings.value(SER_CAPTURESYSKEYS,
                                                         static_cast<int>(CaptureSysKeysMode::CSK_OFF)).toInt());
    audioConfig = static_cast<AudioConfig>(settings.value(SER_AUDIOCFG,
                                                  static_cast<int>(AudioConfig::AC_STEREO)).toInt());
    videoCodecConfig = static_cast<VideoCodecConfig>(settings.value(SER_VIDEOCFG,
                                                  static_cast<int>(VideoCodecConfig::VCC_AUTO)).toInt());
    videoDecoderSelection = static_cast<VideoDecoderSelection>(settings.value(SER_VIDEODEC,
                                                  static_cast<int>(VideoDecoderSelection::VDS_AUTO)).toInt());
    rendererSelection = static_cast<RendererSelection>(settings.value(SER_RENDERER,
                                                  static_cast<int>(RendererSelection::RS_AUTO)).toInt());
    windowMode = static_cast<WindowMode>(settings.value(SER_WINDOWMODE,
                                                        // Try to load from the old preference value too
                                                        static_cast<int>(settings.value(SER_FULLSCREEN, true).toBool() ?
                                                                             recommendedFullScreenMode : WindowMode::WM_WINDOWED)).toInt());
    uiDisplayMode = static_cast<UIDisplayMode>(settings.value(SER_UIDISPLAYMODE,
                                               static_cast<int>(settings.value(SER_STARTWINDOWED, true).toBool() ? UIDisplayMode::UI_WINDOWED
                                                                                                                 : UIDisplayMode::UI_MAXIMIZED)).toInt());
    language = static_cast<Language>(settings.value(SER_LANGUAGE,
                                                    static_cast<int>(Language::LANG_AUTO)).toInt());
    audioVolume = qBound(0, settings.value(SER_AUDIOVOLUME, 100).toInt(), 200);
    audioMuted = settings.value(SER_AUDIOMUTED, false).toBool();
    audioDevice = settings.value(SER_AUDIODEVICE, QString()).toString();
    enhancedPerfOverlay = settings.value(SER_ENHANCEDPERFOVERLAY, true).toBool();
    topStatusBar = settings.value(SER_TOPSTATUSBAR, true).toBool();
    showFloatingBall = settings.value(SER_SHOWFLOATINGBALL, true).toBool();
    showPlusBadge = settings.value(SER_SHOWPLUSBADGE, true).toBool();
    forwardTouchpadGestures = settings.value(SER_FORWARDTOUCHPADGESTURES, false).toBool();
    disableLocalTouchpadGestures = settings.value(SER_DISABLELOCALTOUCHPADGESTURES, false).toBool();
    requestVirtualDisplay = settings.value(SER_REQUESTVIRTUALDISPLAY, false).toBool();
    hotkeyModifier = static_cast<HotkeyModifier>(settings.value(SER_HOTKEYMODIFIER,
                                                                static_cast<int>(HotkeyModifier::HM_CTRL_ALT_SHIFT)).toInt());
    hotkeyQuickMenu = settings.value(SER_HK_QUICKMENU, "o").toString().toLower();
    hotkeyToggleMute = settings.value(SER_HK_TOGGLEMUTE, "u").toString().toLower();
    hotkeyVolumeUp = settings.value(SER_HK_VOLUMEUP, "=").toString().toLower();
    hotkeyVolumeDown = settings.value(SER_HK_VOLUMEDOWN, "-").toString().toLower();
    hotkeyScreenshot = settings.value(SER_HK_SCREENSHOT, "p").toString().toLower();
    hotkeyQuit = settings.value(SER_HK_QUIT, "q").toString().toLower();
    hotkeyToggleFullScreen = settings.value(SER_HK_FULLSCREEN, "x").toString().toLower();
    hotkeyToggleStats = settings.value(SER_HK_STATS, "s").toString().toLower();
    hotkeyToggleMouseMode = settings.value(SER_HK_MOUSEMODE, "m").toString().toLower();
    hotkeyPasteText = settings.value(SER_HK_PASTE, "v").toString().toLower();
    activeProfile = settings.value(SER_ACTIVEPROFILE, "Default").toString();


    // Perform default settings updates as required based on last default version
    if (defaultVer < 1) {
#ifdef Q_OS_DARWIN
        // Update window mode setting on macOS from full-screen (old default) to borderless windowed (new default)
        if (windowMode == WindowMode::WM_FULLSCREEN) {
            windowMode = WindowMode::WM_FULLSCREEN_DESKTOP;
        }
#endif
    }
    if (defaultVer < 2) {
        if (windowMode == WindowMode::WM_FULLSCREEN && WMUtils::isRunningWayland()) {
            windowMode = WindowMode::WM_FULLSCREEN_DESKTOP;
        }
    }

    // Fixup VCC value to the new settings format with codec and HDR separate
    if (videoCodecConfig == VCC_FORCE_HEVC_HDR_DEPRECATED) {
        videoCodecConfig = VCC_AUTO;
        enableHdr = true;
    }
}

bool StreamingPreferences::retranslate()
{
    static QTranslator* translator = nullptr;

#if QT_VERSION < QT_VERSION_CHECK(5, 10, 0)
    if (m_QmlEngine != nullptr) {
        // Dynamic retranslation is not supported until Qt 5.10
        return false;
    }
#endif

    QTranslator* newTranslator = new QTranslator();
    QString languageSuffix = getSuffixFromLanguage(language);

    // Remove the old translator, even if we can't load a new one.
    // Otherwise we'll be stuck with the old translated values instead
    // of defaulting to English.
    if (translator != nullptr) {
        QCoreApplication::removeTranslator(translator);
        delete translator;
        translator = nullptr;
    }

    if (newTranslator->load(QString(":/languages/qml_") + languageSuffix)) {
        qInfo() << "Successfully loaded translation for" << languageSuffix;

        translator = newTranslator;
        QCoreApplication::installTranslator(translator);
    }
    else {
        qInfo() << "No translation available for" << languageSuffix;
        delete newTranslator;
    }

    if (m_QmlEngine != nullptr) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
        // This is a dynamic retranslation from the settings page.
        // We have to kick the QML engine into reloading our text.
        m_QmlEngine->retranslate();
#else
        // Unreachable below Qt 5.10 due to the check above
        Q_ASSERT(false);
#endif
    }
    else {
        // This is a translation from a non-QML context, which means
        // it is probably app startup. There's nothing to refresh.
    }

    return true;
}

QString StreamingPreferences::getSuffixFromLanguage(StreamingPreferences::Language lang)
{
    switch (lang)
    {
    case LANG_DE:
        return "de";
    case LANG_EN:
        return "en";
    case LANG_FR:
        return "fr";
    case LANG_ZH_CN:
        return "zh_CN";
    case LANG_NB_NO:
        return "nb_NO";
    case LANG_RU:
        return "ru";
    case LANG_ES:
        return "es";
    case LANG_JA:
        return "ja";
    case LANG_VI:
        return "vi";
    case LANG_TH:
        return "th";
    case LANG_KO:
        return "ko";
    case LANG_HU:
        return "hu";
    case LANG_NL:
        return "nl";
    case LANG_SV:
        return "sv";
    case LANG_TR:
        return "tr";
    case LANG_UK:
        return "uk";
    case LANG_ZH_TW:
        return "zh_TW";
    case LANG_PT:
        return "pt";
    case LANG_PT_BR:
        return "pt_BR";
    case LANG_EL:
        return "el";
    case LANG_IT:
        return "it";
    case LANG_HI:
        return "hi";
    case LANG_PL:
        return "pl";
    case LANG_CS:
        return "cs";
    case LANG_HE:
        return "he";
    case LANG_CKB:
        return "ckb";
    case LANG_LT:
        return "lt";
    case LANG_ET:
        return "et";
    case LANG_BG:
        return "bg";
    case LANG_EO:
        return "eo";
    case LANG_TA:
        return "ta";
    case LANG_AUTO:
    default:
        return QLocale::system().name();
    }
}

void StreamingPreferences::save()
{
    QSettings settings;
    saveToSettings(settings);
}

void StreamingPreferences::saveToSettings(QSettings& settings) const
{
    settings.setValue(SER_WIDTH, width);
    settings.setValue(SER_HEIGHT, height);
    settings.setValue(SER_FPS, fps);
    settings.setValue(SER_BITRATE, bitrateKbps);
    settings.setValue(SER_UNLOCK_BITRATE, unlockBitrate);
    settings.setValue(SER_AUTOADJUSTBITRATE, autoAdjustBitrate);
    settings.setValue(SER_VSYNC, enableVsync);
    settings.setValue(SER_GAMEOPTS, gameOptimizations);
    settings.setValue(SER_HOSTAUDIO, playAudioOnHost);
    settings.setValue(SER_MULTICONT, multiController);
    settings.setValue(SER_MDNS, enableMdns);
    settings.setValue(SER_QUITAPPAFTER, quitAppAfter);
    settings.setValue(SER_ABSMOUSEMODE, absoluteMouseMode);
    settings.setValue(SER_ABSTOUCHMODE, absoluteTouchMode);
    settings.setValue(SER_FRAMEPACING, framePacing);
    settings.setValue(SER_CONNWARNINGS, connectionWarnings);
    settings.setValue(SER_CONFWARNINGS, configurationWarnings);
    settings.setValue(SER_RICHPRESENCE, richPresence);
    settings.setValue(SER_GAMEPADMOUSE, gamepadMouse);
    settings.setValue(SER_PACKETSIZE, packetSize);
    settings.setValue(SER_DETECTNETBLOCKING, detectNetworkBlocking);
    settings.setValue(SER_SHOWPERFOVERLAY, showPerformanceOverlay);
    settings.setValue(SER_AUDIOCFG, static_cast<int>(audioConfig));
    settings.setValue(SER_HDR, enableHdr);
    settings.setValue(SER_YUV444, enableYUV444);
    settings.setValue(SER_VIDEOCFG, static_cast<int>(videoCodecConfig));
    settings.setValue(SER_VIDEODEC, static_cast<int>(videoDecoderSelection));
    settings.setValue(SER_RENDERER, static_cast<int>(rendererSelection));
    settings.setValue(SER_WINDOWMODE, static_cast<int>(windowMode));
    settings.setValue(SER_UIDISPLAYMODE, static_cast<int>(uiDisplayMode));
    settings.setValue(SER_LANGUAGE, static_cast<int>(language));
    settings.setValue(SER_DEFAULTVER, CURRENT_DEFAULT_VER);
    settings.setValue(SER_SWAPMOUSEBUTTONS, swapMouseButtons);
    settings.setValue(SER_MUTEONFOCUSLOSS, muteOnFocusLoss);
    settings.setValue(SER_BACKGROUNDGAMEPAD, backgroundGamepad);
    settings.setValue(SER_REVERSESCROLL, reverseScrollDirection);
    settings.setValue(SER_SWAPFACEBUTTONS, swapFaceButtons);
    settings.setValue(SER_CAPTURESYSKEYS, captureSysKeysMode);
    settings.setValue(SER_KEEPAWAKE, keepAwake);
    settings.setValue(SER_AUDIOVOLUME, qBound(0, audioVolume, 200));
    settings.setValue(SER_AUDIOMUTED, audioMuted);
    settings.setValue(SER_AUDIODEVICE, audioDevice);
    settings.setValue(SER_ENHANCEDPERFOVERLAY, enhancedPerfOverlay);
    settings.setValue(SER_TOPSTATUSBAR, topStatusBar);
    settings.setValue(SER_SHOWFLOATINGBALL, showFloatingBall);
    settings.setValue(SER_SHOWPLUSBADGE, showPlusBadge);
    settings.setValue(SER_FORWARDTOUCHPADGESTURES, forwardTouchpadGestures);
    settings.setValue(SER_DISABLELOCALTOUCHPADGESTURES, disableLocalTouchpadGestures);
    settings.setValue(SER_REQUESTVIRTUALDISPLAY, requestVirtualDisplay);
    settings.setValue(SER_HOTKEYMODIFIER, static_cast<int>(hotkeyModifier));
    settings.setValue(SER_HK_QUICKMENU, hotkeyQuickMenu);
    settings.setValue(SER_HK_TOGGLEMUTE, hotkeyToggleMute);
    settings.setValue(SER_HK_VOLUMEUP, hotkeyVolumeUp);
    settings.setValue(SER_HK_VOLUMEDOWN, hotkeyVolumeDown);
    settings.setValue(SER_HK_SCREENSHOT, hotkeyScreenshot);
    settings.setValue(SER_HK_QUIT, hotkeyQuit);
    settings.setValue(SER_HK_FULLSCREEN, hotkeyToggleFullScreen);
    settings.setValue(SER_HK_STATS, hotkeyToggleStats);
    settings.setValue(SER_HK_MOUSEMODE, hotkeyToggleMouseMode);
    settings.setValue(SER_HK_PASTE, hotkeyPasteText);
    settings.setValue(SER_ACTIVEPROFILE, activeProfile);
}

void StreamingPreferences::emitAllChanged()
{
    emit displayModeChanged();
    emit bitrateChanged();
    emit unlockBitrateChanged();
    emit autoAdjustBitrateChanged();
    emit enableVsyncChanged();
    emit gameOptimizationsChanged();
    emit playAudioOnHostChanged();
    emit multiControllerChanged();
    emit enableMdnsChanged();
    emit quitAppAfterChanged();
    emit absoluteMouseModeChanged();
    emit absoluteTouchModeChanged();
    emit audioConfigChanged();
    emit videoCodecConfigChanged();
    emit enableHdrChanged();
    emit enableYUV444Changed();
    emit videoDecoderSelectionChanged();
    emit uiDisplayModeChanged();
    emit windowModeChanged();
    emit framePacingChanged();
    emit connectionWarningsChanged();
    emit configurationWarningsChanged();
    emit richPresenceChanged();
    emit gamepadMouseChanged();
    emit detectNetworkBlockingChanged();
    emit showPerformanceOverlayChanged();
    emit mouseButtonsChanged();
    emit muteOnFocusLossChanged();
    emit backgroundGamepadChanged();
    emit reverseScrollDirectionChanged();
    emit swapFaceButtonsChanged();
    emit captureSysKeysModeChanged();
    emit keepAwakeChanged();
    emit rendererSelectionChanged();
    emit audioVolumeChanged();
    emit audioMutedChanged();
    emit audioDeviceChanged();
    emit enhancedPerfOverlayChanged();
    emit topStatusBarChanged();
    emit showFloatingBallChanged();
    emit showPlusBadgeChanged();
    emit forwardTouchpadGesturesChanged();
    emit disableLocalTouchpadGesturesChanged();
    emit requestVirtualDisplayChanged();
    emit hotkeysChanged();
    emit activeProfileChanged();
}

QStringList StreamingPreferences::getAudioOutputDevices()
{
    QStringList devices;
    devices.append(QString()); // Empty string = System Default

    bool wasInit = SDL_WasInit(SDL_INIT_AUDIO) != 0;
    if (!wasInit) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            return devices;
        }
    }

    int count = SDL_GetNumAudioDevices(0);
    for (int i = 0; i < count; i++) {
        const char* name = SDL_GetAudioDeviceName(i, 0);
        if (name != nullptr && name[0] != '\0') {
            devices.append(QString::fromUtf8(name));
        }
    }

    if (!wasInit) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    return devices;
}

QStringList StreamingPreferences::getProfileNames()
{
    QSettings settings;
    settings.beginGroup(SER_PROFILES_GROUP);
    QStringList names = settings.childGroups();
    settings.endGroup();
    names.sort(Qt::CaseInsensitive);
    if (!names.contains("Default")) {
        names.prepend("Default");
    }
    return names;
}

bool StreamingPreferences::saveProfile(const QString& name)
{
    QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }

    QSettings settings;
    settings.beginGroup(SER_PROFILES_GROUP);
    settings.beginGroup(trimmed);
    saveToSettings(settings);
    settings.endGroup();
    settings.endGroup();

    activeProfile = trimmed;
    save();
    emit activeProfileChanged();
    emit profilesListChanged();
    return true;
}

bool StreamingPreferences::loadProfile(const QString& name)
{
    QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }

    QSettings settings;
    settings.beginGroup(SER_PROFILES_GROUP);
    if (!settings.childGroups().contains(trimmed)) {
        settings.endGroup();
        if (trimmed == "Default") {
            activeProfile = "Default";
            emit activeProfileChanged();
            return true;
        }
        return false;
    }

    settings.beginGroup(trimmed);
    loadFromSettings(settings);
    settings.endGroup();
    settings.endGroup();

    activeProfile = trimmed;
    save();
    emitAllChanged();
    return true;
}

bool StreamingPreferences::deleteProfile(const QString& name)
{
    QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed == "Default") {
        return false;
    }

    QSettings settings;
    settings.beginGroup(SER_PROFILES_GROUP);
    settings.remove(trimmed);
    settings.endGroup();

    if (activeProfile == trimmed) {
        activeProfile = "Default";
        save();
        emit activeProfileChanged();
    }
    emit profilesListChanged();
    return true;
}

void StreamingPreferences::applyPreset(const QString& presetId)
{
    if (presetId == "lan_4k_hdr") {
        width = 3840;
        height = 2160;
        fps = 120;
        bitrateKbps = 150000;
        unlockBitrate = true;
        autoAdjustBitrate = false;
        enableHdr = true;
        enableYUV444 = false;
        enableVsync = false;
        framePacing = false;
        absoluteMouseMode = false;
        videoCodecConfig = VCC_AUTO;
        activeProfile = "Preset: LAN 4K 120Hz HDR";
    }
    else if (presetId == "wan_low_latency") {
        width = 1920;
        height = 1080;
        fps = 60;
        bitrateKbps = 15000;
        unlockBitrate = false;
        autoAdjustBitrate = true;
        enableHdr = false;
        enableYUV444 = false;
        enableVsync = true;
        framePacing = false;
        videoCodecConfig = VCC_AUTO;
        activeProfile = "Preset: WAN Low Latency";
    }
    else if (presetId == "remote_office") {
        width = 1920;
        height = 1080;
        fps = 60;
        bitrateKbps = 40000;
        unlockBitrate = false;
        autoAdjustBitrate = true;
        enableHdr = false;
        enableYUV444 = true;
        enableVsync = true;
        framePacing = false;
        absoluteMouseMode = true;
        videoCodecConfig = VCC_AUTO;
        activeProfile = "Preset: Remote Office (YUV 4:4:4)";
    }
    else if (presetId == "competitive_fps") {
        width = 2560;
        height = 1440;
        fps = 144;
        bitrateKbps = 80000;
        unlockBitrate = false;
        autoAdjustBitrate = false;
        enableHdr = false;
        enableYUV444 = false;
        enableVsync = false;
        framePacing = false;
        absoluteMouseMode = false;
        videoCodecConfig = VCC_AUTO;
        activeProfile = "Preset: Competitive 144Hz";
    }
    else {
        return;
    }

    save();
    emitAllChanged();
}

QString StreamingPreferences::getHostProfile(const QString& hostUuid)
{
    if (hostUuid.isEmpty()) {
        return QString();
    }
    QSettings settings;
    settings.beginGroup(SER_HOSTPROFILES_GROUP);
    QString profile = settings.value(hostUuid, QString()).toString();
    settings.endGroup();
    return profile;
}

void StreamingPreferences::setHostProfile(const QString& hostUuid, const QString& profileName)
{
    if (hostUuid.isEmpty()) {
        return;
    }
    QSettings settings;
    settings.beginGroup(SER_HOSTPROFILES_GROUP);
    if (profileName.trimmed().isEmpty()) {
        settings.remove(hostUuid);
    }
    else {
        settings.setValue(hostUuid, profileName.trimmed());
    }
    settings.endGroup();
}

void StreamingPreferences::openWindowsTouchpadSettings()
{
#if defined(Q_OS_WIN32)
    QDesktopServices::openUrl(QUrl("ms-settings:devices-touchpad"));
#endif
}

int StreamingPreferences::getDefaultBitrate(int width, int height, int fps, bool yuv444)
{
    // Don't scale bitrate linearly beyond 60 FPS. It's definitely not a linear
    // bitrate increase for frame rate once we get to values that high.
    float frameRateFactor = (fps <= 60 ? fps : (qSqrt(fps / 60.f) * 60.f)) / 30.f;

    // TODO: Collect some empirical data to see if these defaults make sense.
    // We're just using the values that the Shield used, as we have for years.
    static const struct resTable {
        int pixels;
        int factor;
    } resTable[] {
        { 640 * 360, 1 },
        { 854 * 480, 2 },
        { 1280 * 720, 5 },
        { 1920 * 1080, 10 },
        { 2560 * 1440, 20 },
        { 3840 * 2160, 40 },
        { -1, -1 },
    };

    // Calculate the resolution factor by linear interpolation of the resolution table
    float resolutionFactor;
    int pixels = width * height;
    for (int i = 0;; i++) {
        if (pixels == resTable[i].pixels) {
            // We can bail immediately for exact matches
            resolutionFactor = resTable[i].factor;
            break;
        }
        else if (pixels < resTable[i].pixels) {
            if (i == 0) {
                // Never go below the lowest resolution entry
                resolutionFactor = resTable[i].factor;
            }
            else {
                // Interpolate between the entry greater than the chosen resolution (i) and the entry less than the chosen resolution (i-1)
                resolutionFactor = ((float)(pixels - resTable[i-1].pixels) / (resTable[i].pixels - resTable[i-1].pixels)) * (resTable[i].factor - resTable[i-1].factor) + resTable[i-1].factor;
            }
            break;
        }
        else if (resTable[i].pixels == -1) {
            // Never go above the highest resolution entry
            resolutionFactor = resTable[i-1].factor;
            break;
        }
    }

    if (yuv444) {
        // This is rough estimation based on the fact that 4:4:4 doubles the amount of raw YUV data compared to 4:2:0
        resolutionFactor *= 2;
    }

    return qRound(resolutionFactor * frameRateFactor) * 1000;
}
