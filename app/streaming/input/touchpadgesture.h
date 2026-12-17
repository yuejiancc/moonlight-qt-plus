#pragma once

#include "SDL_compat.h"

#include <QHash>
#include <QVector>
#include <cstdint>

class TouchpadGestureHandler
{
public:
    explicit TouchpadGestureHandler(bool enabled, bool disableLocalGestures = false);
    ~TouchpadGestureHandler();

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_Enabled; }

    void setDisableLocalGestures(bool disable);
    bool isLocalGesturesDisabled() const { return m_LocalGesturesSuppressed; }

    // Crash-safe recovery on app startup: restores backed-up Windows touchpad registry values if left behind
    static void restoreLocalGesturesIfBackedUp();

    // Attach/detach SDL window for OS-native Precision Touchpad Raw Input (Windows synchronous WndProc subclass)
    void attachWindow(SDL_Window* window);
    void detachWindow();

    // Returns true if the event was consumed by touchpad gesture handling
    bool handleSysWMEvent(const SDL_SysWMEvent* event, SDL_Window* window);
    bool handleTouchFingerEvent(const SDL_TouchFingerEvent* event, SDL_Window* window);
    bool handleMultiGestureEvent(const SDL_MultiGestureEvent* event, SDL_Window* window);

    // Returns true if a multi-finger gesture is currently active or recently triggered
    // (used to suppress redundant OS-synthesized mouse/wheel events)
    bool shouldSuppressPointerInput() const;

    // Must be called on focus loss, stream end, or forced reset to guarantee zero stuck keys
    void resetAndReleaseModifiers();

#if defined(Q_OS_WIN32)
    // Internal synchronous Win32 WM_INPUT handler invoked from WndProc subclass
    bool handleWin32RawInput(void* rawInputHandle);
#endif

private:
    struct FingerPos {
        float x;
        float y;
    };

    struct TrackpadContact {
        uint32_t id;
        float x;
        float y;
        bool tipDown;
    };

    bool isTrackpadDevice(SDL_TouchID touchId) const;
    bool hasInputFocus(SDL_Window* window) const;
    void computeCentroid(float& outX, float& outY) const;
    void processRawContacts(const QVector<TrackpadContact>& contacts);

    void pressModifier(uint8_t modifierBit, short vkCode);
    void releaseModifier(uint8_t modifierBit, short vkCode);
    void releaseAllInjectedModifiers();

    void sendAtomicKeyCombo(uint8_t modifierBit, short modifierVk, short keyVk);
    void sendPinchZoomPulse(signed char scrollClicks);
    void triggerAltTabStep(bool reverse);
    void applyLocalGestureSuppression(bool suppress);

    static constexpr float kPinchStepThreshold = 0.030f;
    static constexpr float kSwipeTriggerThreshold = 0.085f;
    static constexpr float kAltTabRepeatThreshold = 0.085f;

    // Windows Virtual-Key codes for Limelight protocol
    static constexpr short kVkTab     = 0x09;
    static constexpr short kVkShift   = 0x10;
    static constexpr short kVkControl = 0x11;
    static constexpr short kVkMenu    = 0x12; // Alt
    static constexpr short kVkD       = 0x44;
    static constexpr short kVkLWin    = 0x5B;

    bool m_Enabled;
    bool m_DisableLocalGesturesPref;
    bool m_LocalGesturesSuppressed;
    bool m_RawInputRegistered;
    bool m_LoggedFirstHidPacket;
    uint8_t m_InjectedModifiers;

    SDL_Window* m_AttachedWindow;
    void* m_AttachedHwnd;

    // Multi-packet (Hybrid Mode) Windows Precision Touchpad frame assembler
    int m_ExpectedFrameContacts;
    QVector<TrackpadContact> m_PendingFrameContacts;
    QHash<uint32_t, FingerPos> m_RawActiveContacts;
    Uint32 m_LastRawReportMs;

    enum class TwoFingerMode {
        None,
        Undecided,
        Scrolling,
        Zooming
    };

    // Pinch zoom state (disambiguated from 2-finger scroll)
    TwoFingerMode m_TwoFingerMode;
    float m_TwoFingerStartDist;
    float m_TwoFingerStartCx;
    float m_TwoFingerStartCy;
    float m_LastPinchDist;
    float m_PinchAccumDist;

    // 3-finger swipe state
    QHash<SDL_FingerID, FingerPos> m_ActiveFingers;
    bool m_ThreeFingerTracking;
    bool m_SwipeTriggered;
    bool m_AltTabActive;
    bool m_ConsumedCurrentTouchCycle;
    float m_SwipeStartX;
    float m_SwipeStartY;
    float m_AltTabAnchorX;

    Uint32 m_SuppressPointerUntilMs;
};
