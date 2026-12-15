#pragma once

#include "SDL_compat.h"
#include <SDL_ttf.h>

#include <QByteArray>
#include <QString>
#include <QVector>

class SdlInputHandler;

class QuickMenu
{
public:
    enum ActionId {
        ActionNone = -1,
        ActionClose = 0,
        ActionToggleMute,
        ActionVolumeSlider,
        ActionToggleStats,
        ActionToggleMouseMode,
        ActionToggleFullscreen,
        ActionToggleGrab,
        ActionSendWinD,
        ActionSendAltTab,
        ActionPasteClipboard,
        ActionDisconnect,
        ActionQuitApp,
        ActionFloatingBall,
        ActionDragHeader
    };

    explicit QuickMenu(SdlInputHandler* inputHandler);
    ~QuickMenu();

    void initialize(bool showFloatingBall);

    bool isOpen() const { return m_Open; }
    bool isFloatingBallVisible() const { return m_ShowFloatingBall && !m_Open; }

    void open();
    void close();
    void toggle();

    void refresh();

    // Returns true if the event was consumed by the floating ball or open menu
    bool handleMouseMotion(const SDL_MouseMotionEvent* event, SDL_Window* window);
    bool handleMouseButton(const SDL_MouseButtonEvent* event, SDL_Window* window);
    bool handleKeyEvent(const SDL_KeyboardEvent* event);
    bool handleControllerButton(const SDL_ControllerButtonEvent* event);

    // Hit-test helper for window coordinates (used by mouse/touch)
    bool isPointOverWidget(int windowX, int windowY, SDL_Window* window) const;

private:
    struct ControlRect {
        ActionId id;
        SDL_Rect rect; // Relative to overlay surface top-left
    };

    void ensureFontsLoaded();
    void renderFloatingBall();
    void renderPanel();

    bool mapWindowToSurface(int winX, int winY, SDL_Window* window, int& outSurfX, int& outSurfY) const;
    void getOverlayOrigin(SDL_Window* window, int& outOriginX, int& outOriginY, int& outDrawW, int& outDrawH) const;
    void clampCustomPosition(SDL_Window* window);
    ActionId hitTest(int surfX, int surfY) const;
    void executeAction(ActionId action);
    void updateVolumeFromSurfaceX(int surfX);

    SdlInputHandler* m_InputHandler;
    bool m_ShowFloatingBall;
    bool m_Open;
    bool m_WasCaptureActiveBeforeOpen;
    bool m_BallHovered;
    bool m_DraggingVolume;
    bool m_DraggingWidget;
    bool m_DragMoved;
    int m_DragStartWinX;
    int m_DragStartWinY;
    int m_DragStartPosX;
    int m_DragStartPosY;
    bool m_HasCustomPos;
    int m_PosX;
    int m_PosY;
    ActionId m_HoveredAction;
    int m_SelectedIndex; // Keyboard/gamepad focus index

    int m_SurfaceWidth;
    int m_SurfaceHeight;
    SDL_Rect m_VolumeTrackRect;
    QVector<ControlRect> m_Controls;

    QByteArray m_FallbackFontData;
    TTF_Font* m_FontTitle;
    TTF_Font* m_FontBody;
    TTF_Font* m_FontSmall;
    TTF_Font* m_FontBall;
};
