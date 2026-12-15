#pragma once

#include <QByteArray>
#include <QReadWriteLock>
#include <QString>
#include <QVector>

#include "SDL_compat.h"
#include <SDL_ttf.h>

namespace Overlay {

enum OverlayType {
    OverlayDebug,
    OverlayStatusUpdate,
    OverlayMax
};

class IOverlayRenderer
{
public:
    virtual ~IOverlayRenderer() = default;

    virtual void notifyOverlayUpdated(OverlayType type) = 0;
};

class OverlayManager
{
public:
    OverlayManager();
    ~OverlayManager();

    bool isOverlayEnabled(OverlayType type);
    char* getOverlayText(OverlayType type);
    void updateOverlayText(OverlayType type, const char* text);
    int getOverlayMaxTextLength();
    void setOverlayTextUpdated(OverlayType type);
    struct StatusBarSegment {
        QString text;
        SDL_Color color;
    };

    void setOverlayState(OverlayType type, bool enabled);
    void setCustomOverlaySurface(OverlayType type, SDL_Surface* surface);
    void setOverlayPosition(OverlayType type, int x, int y, bool useCustomPos);
    bool getOverlayPosition(OverlayType type, int& x, int& y) const;
    void setOverlayTopCenter(OverlayType type, bool topCenter);
    bool isOverlayTopCenter(OverlayType type) const;
    void updateTopStatusBar(OverlayType type, const QVector<StatusBarSegment>& segments);
    SDL_Color getOverlayColor(OverlayType type);
    int getOverlayFontSize(OverlayType type);
    SDL_Surface* getUpdatedOverlaySurface(OverlayType type);

    void setOverlayRenderer(IOverlayRenderer* renderer);

private:
    void notifyOverlayUpdated(OverlayType type);
    SDL_Surface* RenderTextOutlinedWrapped(TTF_Font* font, const char* text, SDL_Color textColor, SDL_Color outlineColor, int outlineWidth, int wrapWidth);

    struct {
        bool enabled;
        int fontSize;
        SDL_Color color;
        char text[1024];

        TTF_Font* font;
        SDL_Surface* surface;
        bool hasCustomPos;
        int customX;
        int customY;
        bool topCenter;
    } m_Overlays[OverlayMax];
    IOverlayRenderer* m_Renderer;
    QByteArray m_FontData;
    TTF_Font* m_StatusBarFont;
    QReadWriteLock m_OverlayRendererLock;
};

}
