#pragma once

#include "SDL_compat.h"

#include <QHash>
#include <cstdint>

class TouchpadGestureHandler
{
public:
    explicit TouchpadGestureHandler(bool enabled);
    ~TouchpadGestureHandler();

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_Enabled; }

    // Returns true if the event was consumed by touchpad gesture handling
    bool handleTouchFingerEvent(const SDL_TouchFingerEvent* event, SDL_Window* window);
    bool handleMultiGestureEvent(const SDL_MultiGestureEvent* event, SDL_Window* window);

    // Must be called on focus loss, stream end, or forced reset to guarantee zero stuck keys
    void resetAndReleaseModifiers();

private:
    struct FingerPos {
        float x;
        float y;
    };

    bool isTrackpadDevice(SDL_TouchID touchId) const;
    bool hasInputFocus(SDL_Window* window) const;
    void computeCentroid(float& outX, float& outY) const;

    void pressModifier(uint8_t modifierBit, short vkCode);
    void releaseModifier(uint8_t modifierBit, short vkCode);
    void releaseAllInjectedModifiers();

    void sendAtomicKeyCombo(uint8_t modifierBit, short modifierVk, short keyVk);
    void sendPinchZoomPulse(signed char scrollClicks);
    void triggerAltTabStep(bool reverse);

    static constexpr float kPinchStepThreshold = 0.04f;
    static constexpr float kSwipeTriggerThreshold = 0.12f;
    static constexpr float kAltTabRepeatThreshold = 0.10f;

    // Windows Virtual-Key codes for Limelight protocol
    static constexpr short kVkTab     = 0x09;
    static constexpr short kVkShift   = 0x10;
    static constexpr short kVkControl = 0x11;
    static constexpr short kVkMenu    = 0x12; // Alt
    static constexpr short kVkD       = 0x44;
    static constexpr short kVkLWin    = 0x5B;

    bool m_Enabled;
    uint8_t m_InjectedModifiers;

    // Pinch zoom state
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
};
