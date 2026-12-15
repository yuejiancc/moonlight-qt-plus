#include "touchpadgesture.h"

#include <Limelight.h>
#include <cmath>

TouchpadGestureHandler::TouchpadGestureHandler(bool enabled)
    : m_Enabled(enabled),
      m_InjectedModifiers(0),
      m_PinchAccumDist(0.0f),
      m_ThreeFingerTracking(false),
      m_SwipeTriggered(false),
      m_AltTabActive(false),
      m_ConsumedCurrentTouchCycle(false),
      m_SwipeStartX(0.0f),
      m_SwipeStartY(0.0f),
      m_AltTabAnchorX(0.0f)
{
}

TouchpadGestureHandler::~TouchpadGestureHandler()
{
    resetAndReleaseModifiers();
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

bool TouchpadGestureHandler::handleMultiGestureEvent(const SDL_MultiGestureEvent* event, SDL_Window* window)
{
    if (!m_Enabled || event == nullptr || !hasInputFocus(window)) {
        return false;
    }

    if (!isTrackpadDevice(event->touchId)) {
        return false;
    }

    // 2-finger pinch zoom: accumulate dDist and emit Ctrl + vertical scroll pulses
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
                        // 3-finger swipe up -> Win + Tab (Task View)
                        sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkTab);
                    }
                    else {
                        // 3-finger swipe down -> Win + D (Show Desktop)
                        sendAtomicKeyCombo(MODIFIER_META, kVkLWin, kVkD);
                    }
                }
                else if (absDx >= absDy && absDx >= kSwipeTriggerThreshold) {
                    // 3-finger swipe left/right -> Alt + Tab (keep Alt held until fingers lift)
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
            // All fingers lifted: release any held modifiers (e.g. Alt from Alt+Tab) and reset cycle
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
