#include "touchpadgesture.h"

#include <Limelight.h>
#include <SDL_syswm.h>
#include <QSettings>
#include <cmath>
#include <vector>

#if defined(Q_OS_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <hidsdi.h>
#include <hidpi.h>

namespace {
const wchar_t* kPrecisionTouchPadRegPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\PrecisionTouchPad";
const wchar_t* kLocalGestureKeys[] = {
    L"ThreeFingerSlideEnabled",
    L"ThreeFingerTapEnabled",
    L"FourFingerSlideEnabled",
    L"FourFingerTapEnabled"
};
const char* kBackupGroup = "localTouchpadGestureBackup";

void broadcastTouchpadSettingsChanged()
{
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"PrecisionTouchPad"),
                        SMTO_ABORTIFHUNG, 300, nullptr);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        0,
                        SMTO_ABORTIFHUNG, 300, nullptr);
}
} // namespace
#endif

TouchpadGestureHandler::TouchpadGestureHandler(bool enabled, bool disableLocalGestures)
    : m_Enabled(enabled),
      m_DisableLocalGesturesPref(disableLocalGestures),
      m_LocalGesturesSuppressed(false),
      m_RawInputRegistered(false),
      m_InjectedModifiers(0),
      m_PinchTracking(false),
      m_LastPinchDist(0.0f),
      m_PinchAccumDist(0.0f),
      m_ThreeFingerTracking(false),
      m_SwipeTriggered(false),
      m_AltTabActive(false),
      m_ConsumedCurrentTouchCycle(false),
      m_SwipeStartX(0.0f),
      m_SwipeStartY(0.0f),
      m_AltTabAnchorX(0.0f),
      m_SuppressPointerUntilMs(0)
{
}

TouchpadGestureHandler::~TouchpadGestureHandler()
{
    applyLocalGestureSuppression(false);
    detachWindow();
    resetAndReleaseModifiers();
}

void TouchpadGestureHandler::setDisableLocalGestures(bool disable)
{
    m_DisableLocalGesturesPref = disable;
    applyLocalGestureSuppression(disable);
}

void TouchpadGestureHandler::restoreLocalGesturesIfBackedUp()
{
#if defined(Q_OS_WIN32)
    QSettings settings;
    settings.beginGroup(kBackupGroup);
    bool hasBackup = settings.value("active", false).toBool();
    if (!hasBackup) {
        settings.endGroup();
        return;
    }

    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kPrecisionTouchPadRegPath, 0, KEY_SET_VALUE, &hKey) == ERROR_SUCCESS) {
        for (const wchar_t* keyName : kLocalGestureKeys) {
            QString qName = QString::fromWCharArray(keyName);
            bool existed = settings.value(qName + "_exists", false).toBool();
            if (existed) {
                DWORD origVal = static_cast<DWORD>(settings.value(qName + "_val", 1).toUInt());
                RegSetValueExW(hKey, keyName, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&origVal), sizeof(origVal));
            }
            else {
                RegDeleteValueW(hKey, keyName);
            }
        }
        RegCloseKey(hKey);
        broadcastTouchpadSettingsChanged();
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Restored Windows Precision Touchpad 3/4-finger gesture settings");
    }

    settings.remove("");
    settings.endGroup();
    settings.sync();
#endif
}

void TouchpadGestureHandler::applyLocalGestureSuppression(bool suppress)
{
#if defined(Q_OS_WIN32)
    if (suppress == m_LocalGesturesSuppressed) {
        return;
    }

    if (suppress) {
        HKEY hKey = nullptr;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, kPrecisionTouchPadRegPath, 0, nullptr, 0,
                            KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Failed to open PrecisionTouchPad registry key");
            return;
        }

        QSettings settings;
        settings.beginGroup(kBackupGroup);
        // Only back up original values once to avoid overwriting them with 0
        if (!settings.value("active", false).toBool()) {
            for (const wchar_t* keyName : kLocalGestureKeys) {
                QString qName = QString::fromWCharArray(keyName);
                DWORD val = 0;
                DWORD type = 0;
                DWORD size = sizeof(val);
                if (RegQueryValueExW(hKey, keyName, nullptr, &type, reinterpret_cast<LPBYTE>(&val), &size) == ERROR_SUCCESS && type == REG_DWORD) {
                    settings.setValue(qName + "_exists", true);
                    settings.setValue(qName + "_val", static_cast<uint>(val));
                }
                else {
                    settings.setValue(qName + "_exists", false);
                }
            }
            settings.setValue("active", true);
            settings.sync();
        }
        settings.endGroup();

        DWORD zero = 0;
        for (const wchar_t* keyName : kLocalGestureKeys) {
            RegSetValueExW(hKey, keyName, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&zero), sizeof(zero));
        }
        RegCloseKey(hKey);

        broadcastTouchpadSettingsChanged();
        m_LocalGesturesSuppressed = true;
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "Disabled local Windows 3/4-finger touchpad gestures for streaming");
    }
    else {
        restoreLocalGesturesIfBackedUp();
        m_LocalGesturesSuppressed = false;
    }
#else
    Q_UNUSED(suppress);
#endif
}

void TouchpadGestureHandler::setEnabled(bool enabled)
{
    if (m_Enabled == enabled) {
        return;
    }
    m_Enabled = enabled;
    if (!m_Enabled) {
        resetAndReleaseModifiers();
    }
}

void TouchpadGestureHandler::attachWindow(SDL_Window* window)
{
#if defined(Q_OS_WIN32)
    if (m_DisableLocalGesturesPref) {
        applyLocalGestureSuppression(true);
    }

    if (!m_Enabled || window == nullptr || m_RawInputRegistered) {
        return;
    }

    SDL_SysWMinfo wmInfo;
    SDL_VERSION(&wmInfo.version);
    if (!SDL_GetWindowWMInfo(window, &wmInfo) || wmInfo.subsystem != SDL_SYSWM_WINDOWS) {
        return;
    }

    SDL_EventState(SDL_SYSWMEVENT, SDL_ENABLE);

    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x0D; // HID_USAGE_PAGE_DIGITIZER
    rid.usUsage = 0x05;     // HID_USAGE_DIGITIZER_TOUCH_PAD (Windows Precision Touchpad)
    rid.dwFlags = 0;        // Foreground only
    rid.hwndTarget = wmInfo.info.win.window;

    if (RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        m_RawInputRegistered = true;
        SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION,
                    "Registered Windows Precision Touchpad Raw Input for gesture forwarding");
    }
    else {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "RegisterRawInputDevices(Precision Touchpad) failed: %lu",
                    GetLastError());
    }
#else
    Q_UNUSED(window);
#endif
}

void TouchpadGestureHandler::detachWindow()
{
#if defined(Q_OS_WIN32)
    applyLocalGestureSuppression(false);

    if (!m_RawInputRegistered) {
        return;
    }

    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x0D;
    rid.usUsage = 0x05;
    rid.dwFlags = RIDEV_REMOVE;
    rid.hwndTarget = nullptr;
    RegisterRawInputDevices(&rid, 1, sizeof(rid));
    m_RawInputRegistered = false;
#endif
}

bool TouchpadGestureHandler::shouldSuppressPointerInput() const
{
    if (!m_Enabled) {
        return false;
    }
    if (m_ThreeFingerTracking || m_AltTabActive || m_PinchTracking) {
        return true;
    }
    if (m_SuppressPointerUntilMs != 0 && !SDL_TICKS_PASSED(SDL_GetTicks(), m_SuppressPointerUntilMs)) {
        return true;
    }
    return false;
}

bool TouchpadGestureHandler::isTrackpadDevice(SDL_TouchID touchId) const
{
#if SDL_VERSION_ATLEAST(2, 0, 10)
    // Only intercept indirect touch devices (trackpads/touchpads),
    // never direct touchscreens which have their own absolute/relative touch paths.
    return SDL_GetTouchDeviceType(touchId) != SDL_TOUCH_DEVICE_DIRECT;
#else
    Q_UNUSED(touchId);
    return false;
#endif
}

bool TouchpadGestureHandler::hasInputFocus(SDL_Window* window) const
{
    if (window == nullptr) {
        return false;
    }
    return (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

void TouchpadGestureHandler::computeCentroid(float& outX, float& outY) const
{
    if (m_ActiveFingers.isEmpty()) {
        outX = 0.0f;
        outY = 0.0f;
        return;
    }

    float sumX = 0.0f;
    float sumY = 0.0f;
    for (auto it = m_ActiveFingers.cbegin(); it != m_ActiveFingers.cend(); ++it) {
        sumX += it.value().x;
        sumY += it.value().y;
    }
    float invCount = 1.0f / static_cast<float>(m_ActiveFingers.size());
    outX = sumX * invCount;
    outY = sumY * invCount;
}

void TouchpadGestureHandler::pressModifier(uint8_t modifierBit, short vkCode)
{
    if ((m_InjectedModifiers & modifierBit) == 0) {
        m_InjectedModifiers |= modifierBit;
        LiSendKeyboardEvent(vkCode, KEY_ACTION_DOWN, static_cast<char>(m_InjectedModifiers));
    }
}

void TouchpadGestureHandler::releaseModifier(uint8_t modifierBit, short vkCode)
{
    if ((m_InjectedModifiers & modifierBit) != 0) {
        m_InjectedModifiers &= static_cast<uint8_t>(~modifierBit);
        LiSendKeyboardEvent(vkCode, KEY_ACTION_UP, static_cast<char>(m_InjectedModifiers));
    }
}

void TouchpadGestureHandler::releaseAllInjectedModifiers()
{
    if (m_InjectedModifiers == 0) {
        return;
    }

    // Release in reverse order to guarantee clean host key state
    releaseModifier(MODIFIER_SHIFT, kVkShift);
    releaseModifier(MODIFIER_ALT, kVkMenu);
    releaseModifier(MODIFIER_CTRL, kVkControl);
    releaseModifier(MODIFIER_META, kVkLWin);
    m_InjectedModifiers = 0;
}

void TouchpadGestureHandler::resetAndReleaseModifiers()
{
    releaseAllInjectedModifiers();
    m_PinchTracking = false;
    m_LastPinchDist = 0.0f;
    m_PinchAccumDist = 0.0f;
    m_ActiveFingers.clear();
    m_ThreeFingerTracking = false;
    m_SwipeTriggered = false;
    m_AltTabActive = false;
    m_ConsumedCurrentTouchCycle = false;
}

void TouchpadGestureHandler::sendAtomicKeyCombo(uint8_t modifierBit, short modifierVk, short keyVk)
{
    pressModifier(modifierBit, modifierVk);
    LiSendKeyboardEvent(keyVk, KEY_ACTION_DOWN, static_cast<char>(m_InjectedModifiers));
    LiSendKeyboardEvent(keyVk, KEY_ACTION_UP, static_cast<char>(m_InjectedModifiers));
    releaseModifier(modifierBit, modifierVk);
}

void TouchpadGestureHandler::sendPinchZoomPulse(signed char scrollClicks)
{
    pressModifier(MODIFIER_CTRL, kVkControl);
    LiSendScrollEvent(scrollClicks);
    releaseModifier(MODIFIER_CTRL, kVkControl);
}

void TouchpadGestureHandler::triggerAltTabStep(bool reverse)
{
    pressModifier(MODIFIER_ALT, kVkMenu);
    if (reverse) {
        pressModifier(MODIFIER_SHIFT, kVkShift);
        LiSendKeyboardEvent(kVkTab, KEY_ACTION_DOWN, static_cast<char>(m_InjectedModifiers));
        LiSendKeyboardEvent(kVkTab, KEY_ACTION_UP, static_cast<char>(m_InjectedModifiers));
        releaseModifier(MODIFIER_SHIFT, kVkShift);
    }
    else {
        LiSendKeyboardEvent(kVkTab, KEY_ACTION_DOWN, static_cast<char>(m_InjectedModifiers));
        LiSendKeyboardEvent(kVkTab, KEY_ACTION_UP, static_cast<char>(m_InjectedModifiers));
    }
}

void TouchpadGestureHandler::processRawContacts(const QVector<TrackpadContact>& contacts)
{
    const int count = contacts.size();

    if (count == 0) {
        if (m_ThreeFingerTracking || m_AltTabActive || m_PinchTracking || m_InjectedModifiers != 0) {
            m_SuppressPointerUntilMs = SDL_GetTicks() + 140;
        }
        resetAndReleaseModifiers();
        return;
    }

    // --- 3-finger swipe recognition ---
    if (count >= 3) {
        m_PinchTracking = false;
        m_PinchAccumDist = 0.0f;

        float cx = 0.0f, cy = 0.0f;
        for (int i = 0; i < 3; i++) {
            cx += contacts[i].x;
            cy += contacts[i].y;
        }
        cx /= 3.0f;
        cy /= 3.0f;

        if (!m_ThreeFingerTracking) {
            m_ThreeFingerTracking = true;
            m_SwipeTriggered = false;
            m_AltTabActive = false;
            m_ConsumedCurrentTouchCycle = true;
            m_SwipeStartX = cx;
            m_SwipeStartY = cy;
            m_AltTabAnchorX = cx;
            m_SuppressPointerUntilMs = SDL_GetTicks() + 200;
            return;
        }

        m_SuppressPointerUntilMs = SDL_GetTicks() + 200;

        if (m_AltTabActive) {
            float stepDx = cx - m_AltTabAnchorX;
            if (stepDx >= kAltTabRepeatThreshold) {
                m_AltTabAnchorX = cx;
                triggerAltTabStep(false);
            }
            else if (stepDx <= -kAltTabRepeatThreshold) {
                m_AltTabAnchorX = cx;
                triggerAltTabStep(true);
            }
        }
        else if (!m_SwipeTriggered) {
            float dx = cx - m_SwipeStartX;
            float dy = cy - m_SwipeStartY;
            float absDx = std::fabs(dx);
            float absDy = std::fabs(dy);

            if (absDy > absDx && absDy >= kSwipeTriggerThreshold) {
                m_SwipeTriggered = true;
                if (dy < 0.0f) {
                    sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkTab);
                }
                else {
                    sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkD);
                }
            }
            else if (absDx >= absDy && absDx >= kSwipeTriggerThreshold) {
                m_SwipeTriggered = true;
                m_AltTabActive = true;
                m_AltTabAnchorX = cx;
                triggerAltTabStep(dx < 0.0f);
            }
        }
        return;
    }

    // --- 2-finger pinch zoom recognition ---
    if (count == 2 && !m_ThreeFingerTracking && !m_AltTabActive) {
        float dx = contacts[0].x - contacts[1].x;
        float dy = contacts[0].y - contacts[1].y;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (!m_PinchTracking) {
            m_PinchTracking = true;
            m_LastPinchDist = dist;
            m_PinchAccumDist = 0.0f;
            return;
        }

        float delta = dist - m_LastPinchDist;
        m_LastPinchDist = dist;
        m_PinchAccumDist += delta;

        if (m_PinchAccumDist >= kPinchStepThreshold) {
            m_PinchAccumDist = 0.0f;
            m_SuppressPointerUntilMs = SDL_GetTicks() + 180;
            sendPinchZoomPulse(1); // Zoom in
        }
        else if (m_PinchAccumDist <= -kPinchStepThreshold) {
            m_PinchAccumDist = 0.0f;
            m_SuppressPointerUntilMs = SDL_GetTicks() + 180;
            sendPinchZoomPulse(-1); // Zoom out
        }
        return;
    }

    // Fewer than 2 fingers: end pinch tracking
    m_PinchTracking = false;
    m_PinchAccumDist = 0.0f;
}

bool TouchpadGestureHandler::handleSysWMEvent(const SDL_SysWMEvent* event, SDL_Window* window)
{
#if defined(Q_OS_WIN32)
    if (!m_Enabled || event == nullptr || event->msg == nullptr) {
        return false;
    }

    if (event->msg->subsystem != SDL_SYSWM_WINDOWS || event->msg->msg.win.msg != WM_INPUT) {
        return false;
    }

    if (!hasInputFocus(window)) {
        resetAndReleaseModifiers();
        return false;
    }

    HRAWINPUT hRawInput = reinterpret_cast<HRAWINPUT>(event->msg->msg.win.lParam);
    UINT rawSize = 0;
    if (GetRawInputData(hRawInput, RID_INPUT, nullptr, &rawSize, sizeof(RAWINPUTHEADER)) != 0 || rawSize == 0) {
        return false;
    }

    std::vector<BYTE> rawBuf(rawSize);
    if (GetRawInputData(hRawInput, RID_INPUT, rawBuf.data(), &rawSize, sizeof(RAWINPUTHEADER)) != rawSize) {
        return false;
    }

    const RAWINPUT* raw = reinterpret_cast<const RAWINPUT*>(rawBuf.data());
    if (raw->header.dwType != RIM_TYPEHID) {
        return false;
    }

    // Fetch HID preparsed data for this device
    UINT preparsedSize = 0;
    if (GetRawInputDeviceInfoW(raw->header.hDevice, RIDI_PREPARSEDDATA, nullptr, &preparsedSize) != 0 || preparsedSize == 0) {
        return false;
    }

    std::vector<BYTE> preparsedBuf(preparsedSize);
    if (GetRawInputDeviceInfoW(raw->header.hDevice, RIDI_PREPARSEDDATA, preparsedBuf.data(), &preparsedSize) == static_cast<UINT>(-1)) {
        return false;
    }

    PHIDP_PREPARSED_DATA preparsed = reinterpret_cast<PHIDP_PREPARSED_DATA>(preparsedBuf.data());
    HIDP_CAPS caps = {};
    if (HidP_GetCaps(preparsed, &caps) != HIDP_STATUS_SUCCESS) {
        return false;
    }

    // Verify this HID device is a Precision Touchpad (UsagePage 0x0D, Usage 0x05)
    if (caps.UsagePage != 0x0D || caps.Usage != 0x05) {
        return false;
    }

    USHORT valueCapsCount = caps.NumberInputValueCaps;
    std::vector<HIDP_VALUE_CAPS> valueCaps(valueCapsCount);
    if (valueCapsCount == 0 ||
        HidP_GetValueCaps(HidP_Input, valueCaps.data(), &valueCapsCount, preparsed) != HIDP_STATUS_SUCCESS) {
        return false;
    }

    USHORT buttonCapsCount = caps.NumberInputButtonCaps;
    std::vector<HIDP_BUTTON_CAPS> buttonCaps(buttonCapsCount);
    if (buttonCapsCount > 0) {
        HidP_GetButtonCaps(HidP_Input, buttonCaps.data(), &buttonCapsCount, preparsed);
    }

    const BYTE* reportPtr = raw->data.hid.bRawData;
    const DWORD reportSize = raw->data.hid.dwSizeHid;
    const DWORD reportCount = raw->data.hid.dwCount;

    for (DWORD r = 0; r < reportCount; r++) {
        PCHAR report = reinterpret_cast<PCHAR>(const_cast<BYTE*>(reportPtr + r * reportSize));

        // Discover all distinct contact link collections that carry X/Y
        struct ContactSlot {
            USHORT linkCollection;
            LONG minX, maxX;
            LONG minY, maxY;
            bool hasX, hasY;
        };
        QHash<USHORT, ContactSlot> slotsByLink;

        for (USHORT i = 0; i < valueCapsCount; i++) {
            const HIDP_VALUE_CAPS& vc = valueCaps[i];
            if (vc.IsRange) {
                continue;
            }
            if (vc.UsagePage == 0x01 && vc.NotRange.Usage == 0x30) { // Generic Desktop X
                auto& s = slotsByLink[vc.LinkCollection];
                s.linkCollection = vc.LinkCollection;
                s.minX = vc.LogicalMin;
                s.maxX = vc.LogicalMax;
                s.hasX = true;
            }
            else if (vc.UsagePage == 0x01 && vc.NotRange.Usage == 0x31) { // Generic Desktop Y
                auto& s = slotsByLink[vc.LinkCollection];
                s.linkCollection = vc.LinkCollection;
                s.minY = vc.LogicalMin;
                s.maxY = vc.LogicalMax;
                s.hasY = true;
            }
        }

        QVector<TrackpadContact> activeContacts;
        for (auto it = slotsByLink.cbegin(); it != slotsByLink.cend(); ++it) {
            const ContactSlot& slot = it.value();
            if (!slot.hasX || !slot.hasY || slot.maxX <= slot.minX || slot.maxY <= slot.minY) {
                continue;
            }

            // Check Tip Switch (UsagePage 0x0D, Usage 0x42) in this link collection
            ULONG usageLen = 8;
            USAGE usages[8] = {};
            bool tipDown = false;
            if (HidP_GetUsages(HidP_Input, 0x0D, slot.linkCollection, usages, &usageLen, preparsed, report, reportSize) == HIDP_STATUS_SUCCESS) {
                for (ULONG u = 0; u < usageLen; u++) {
                    if (usages[u] == 0x42) { // Tip Switch
                        tipDown = true;
                        break;
                    }
                }
            }

            if (!tipDown) {
                continue;
            }

            ULONG rawX = 0, rawY = 0, contactId = slot.linkCollection;
            if (HidP_GetUsageValue(HidP_Input, 0x01, slot.linkCollection, 0x30, &rawX, preparsed, report, reportSize) != HIDP_STATUS_SUCCESS ||
                HidP_GetUsageValue(HidP_Input, 0x01, slot.linkCollection, 0x31, &rawY, preparsed, report, reportSize) != HIDP_STATUS_SUCCESS) {
                continue;
            }
            HidP_GetUsageValue(HidP_Input, 0x0D, slot.linkCollection, 0x51, &contactId, preparsed, report, reportSize);

            float normX = static_cast<float>(static_cast<LONG>(rawX) - slot.minX) / static_cast<float>(slot.maxX - slot.minX);
            float normY = static_cast<float>(static_cast<LONG>(rawY) - slot.minY) / static_cast<float>(slot.maxY - slot.minY);
            activeContacts.append({ static_cast<uint32_t>(contactId), normX, normY });
        }

        processRawContacts(activeContacts);
    }

    return true;
#else
    Q_UNUSED(event);
    Q_UNUSED(window);
    return false;
#endif
}

bool TouchpadGestureHandler::handleMultiGestureEvent(const SDL_MultiGestureEvent* event, SDL_Window* window)
{
    if (!m_Enabled || event == nullptr || !hasInputFocus(window)) {
        return false;
    }

    if (!isTrackpadDevice(event->touchId)) {
        return false;
    }

    // 2-finger pinch zoom (Linux / macOS SDL_MULTIGESTURE fallback)
    if (event->numFingers == 2 && !m_ThreeFingerTracking && !m_AltTabActive) {
        m_PinchAccumDist += event->dDist;

        if (m_PinchAccumDist >= kPinchStepThreshold) {
            m_PinchAccumDist = 0.0f;
            sendPinchZoomPulse(1); // Pinch open -> Zoom in (Scroll Up)
        }
        else if (m_PinchAccumDist <= -kPinchStepThreshold) {
            m_PinchAccumDist = 0.0f;
            sendPinchZoomPulse(-1); // Pinch close -> Zoom out (Scroll Down)
        }
        return true;
    }

    return m_ThreeFingerTracking || m_ConsumedCurrentTouchCycle;
}

bool TouchpadGestureHandler::handleTouchFingerEvent(const SDL_TouchFingerEvent* event, SDL_Window* window)
{
    if (!m_Enabled || event == nullptr) {
        return false;
    }

    if (!isTrackpadDevice(event->touchId)) {
        return false;
    }

    if (!hasInputFocus(window)) {
        resetAndReleaseModifiers();
        return false;
    }

    switch (event->type) {
    case SDL_FINGERDOWN:
        m_ActiveFingers.insert(event->fingerId, { event->x, event->y });
        if (m_ActiveFingers.size() == 3 && !m_ThreeFingerTracking) {
            m_ThreeFingerTracking = true;
            m_SwipeTriggered = false;
            m_AltTabActive = false;
            m_ConsumedCurrentTouchCycle = true;
            m_PinchAccumDist = 0.0f;
            computeCentroid(m_SwipeStartX, m_SwipeStartY);
            m_AltTabAnchorX = m_SwipeStartX;
        }
        break;

    case SDL_FINGERMOTION:
        if (m_ActiveFingers.contains(event->fingerId)) {
            m_ActiveFingers[event->fingerId] = { event->x, event->y };
        }

        if (m_ThreeFingerTracking && m_ActiveFingers.size() == 3) {
            float cx = 0.0f, cy = 0.0f;
            computeCentroid(cx, cy);

            if (m_AltTabActive) {
                float stepDx = cx - m_AltTabAnchorX;
                if (stepDx >= kAltTabRepeatThreshold) {
                    m_AltTabAnchorX = cx;
                    triggerAltTabStep(false);
                }
                else if (stepDx <= -kAltTabRepeatThreshold) {
                    m_AltTabAnchorX = cx;
                    triggerAltTabStep(true);
                }
            }
            else if (!m_SwipeTriggered) {
                float dx = cx - m_SwipeStartX;
                float dy = cy - m_SwipeStartY;
                float absDx = std::fabs(dx);
                float absDy = std::fabs(dy);

                if (absDy > absDx && absDy >= kSwipeTriggerThreshold) {
                    m_SwipeTriggered = true;
                    if (dy < 0.0f) {
                        sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkTab);
                    }
                    else {
                        sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkD);
                    }
                }
                else if (absDx >= absDy && absDx >= kSwipeTriggerThreshold) {
                    m_SwipeTriggered = true;
                    m_AltTabActive = true;
                    m_AltTabAnchorX = cx;
                    triggerAltTabStep(dx < 0.0f);
                }
            }
        }
        break;

    case SDL_FINGERUP:
        m_ActiveFingers.remove(event->fingerId);
        if (m_ActiveFingers.size() < 2) {
            m_PinchAccumDist = 0.0f;
        }
        if (m_ActiveFingers.isEmpty()) {
            bool wasConsumed = m_ConsumedCurrentTouchCycle || m_ThreeFingerTracking;
            resetAndReleaseModifiers();
            return wasConsumed;
        }
        break;

    default:
        break;
    }

    return m_ThreeFingerTracking || m_ConsumedCurrentTouchCycle;
}
