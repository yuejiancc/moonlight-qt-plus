#include "overlaymanager.h"
#include "path.h"

#include <QFile>
#include <QString>

#include <algorithm>
#include <cmath>
#include <string.h>

using namespace Overlay;

OverlayManager::OverlayManager() :
    m_Renderer(nullptr),
    m_FontData(Path::readDataFile("ModeSeven.ttf")),
    m_StatusBarFont(nullptr)
{
    memset(m_Overlays, 0, sizeof(m_Overlays));

    m_Overlays[OverlayType::OverlayDebug].color = {0xE8, 0xF0, 0xFF, 0xFF};
    m_Overlays[OverlayType::OverlayDebug].fontSize = 18;

    m_Overlays[OverlayType::OverlayStatusUpdate].color = {0xFF, 0xF5, 0xE0, 0xFF};
    m_Overlays[OverlayType::OverlayStatusUpdate].fontSize = 24;

    // While TTF will usually not be initialized here, it is valid for that not to
    // be the case, since Session destruction is deferred and could overlap with
    // the lifetime of a new Session object.
    //SDL_assert(TTF_WasInit() == 0);

    if (TTF_Init() != 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "TTF_Init() failed: %s",
                    TTF_GetError());
        return;
    }
}

OverlayManager::~OverlayManager()
{
    for (int i = 0; i < OverlayType::OverlayMax; i++) {
        if (m_Overlays[i].surface != nullptr) {
            SDL_FreeSurface(m_Overlays[i].surface);
        }
        if (m_Overlays[i].font != nullptr) {
            TTF_CloseFont(m_Overlays[i].font);
        }
    }

    if (m_StatusBarFont != nullptr) {
        TTF_CloseFont(m_StatusBarFont);
        m_StatusBarFont = nullptr;
    }

    TTF_Quit();

    // For similar reasons to the comment in the constructor, this will usually,
    // but not always, deinitialize TTF. In the cases where Session objects overlap
    // in lifetime, there may be an additional reference on TTF for the new Session
    // that means it will not be cleaned up here.
    //SDL_assert(TTF_WasInit() == 0);
}

bool OverlayManager::isOverlayEnabled(OverlayType type)
{
    return m_Overlays[type].enabled;
}

char* OverlayManager::getOverlayText(OverlayType type)
{
    return m_Overlays[type].text;
}

void OverlayManager::updateOverlayText(OverlayType type, const char* text)
{
    SDL_utf8strlcpy(m_Overlays[type].text, text, sizeof(m_Overlays[0].text));
    setOverlayTextUpdated(type);
}

int OverlayManager::getOverlayMaxTextLength()
{
    return sizeof(m_Overlays[0].text);
}

int OverlayManager::getOverlayFontSize(OverlayType type)
{
    return m_Overlays[type].fontSize;
}

SDL_Surface* OverlayManager::getUpdatedOverlaySurface(OverlayType type)
{
    // If a new surface is available, return it. If not, return nullptr.
    // Caller must free the surface on success.
    return (SDL_Surface*)SDL_AtomicSetPtr((void**)&m_Overlays[type].surface, nullptr);
}

void OverlayManager::setOverlayTextUpdated(OverlayType type)
{
    // Only update the overlay state if it's enabled. If it's not enabled,
    // the renderer has already been notified by setOverlayState().
    if (m_Overlays[type].enabled) {
        notifyOverlayUpdated(type);
    }
}

void OverlayManager::setOverlayState(OverlayType type, bool enabled)
{
    bool stateChanged = m_Overlays[type].enabled != enabled;

    m_Overlays[type].enabled = enabled;

    if (stateChanged) {
        if (!enabled) {
            // Set the text to empty string on disable
            m_Overlays[type].text[0] = 0;
        }

        notifyOverlayUpdated(type);
    }
}

void OverlayManager::setCustomOverlaySurface(OverlayType type, SDL_Surface* surface)
{
    QReadLocker lock(&m_OverlayRendererLock);

    m_Overlays[type].enabled = (surface != nullptr);
    m_Overlays[type].text[0] = 0;

    SDL_Surface* oldSurface = (SDL_Surface*)SDL_AtomicSetPtr(
        (void**)&m_Overlays[type].surface,
        surface);

    if (m_Renderer != nullptr) {
        m_Renderer->notifyOverlayUpdated(type);
    }

    if (oldSurface != nullptr) {
        SDL_FreeSurface(oldSurface);
    }
}

void OverlayManager::setOverlayPosition(OverlayType type, int x, int y, bool useCustomPos)
{
    m_Overlays[type].hasCustomPos = useCustomPos;
    m_Overlays[type].customX = x;
    m_Overlays[type].customY = y;
}

bool OverlayManager::getOverlayPosition(OverlayType type, int& x, int& y) const
{
    if (!m_Overlays[type].hasCustomPos) {
        return false;
    }
    x = m_Overlays[type].customX;
    y = m_Overlays[type].customY;
    return true;
}

void OverlayManager::setOverlayTopCenter(OverlayType type, bool topCenter)
{
    m_Overlays[type].topCenter = topCenter;
}

bool OverlayManager::isOverlayTopCenter(OverlayType type) const
{
    return m_Overlays[type].topCenter;
}

void OverlayManager::updateTopStatusBar(OverlayType type, const QVector<StatusBarSegment>& segments)
{
    if (!m_Overlays[type].enabled || segments.isEmpty()) {
        return;
    }

    if (m_StatusBarFont == nullptr) {
        static const char* kCandidates[] = {
#if defined(Q_OS_WIN32)
            "C:/Windows/Fonts/segoeuib.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
#elif defined(Q_OS_DARWIN)
            "/System/Library/Fonts/SFNS.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
#else
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
#endif
        };
        for (const char* path : kCandidates) {
            if (QFile::exists(QString::fromUtf8(path))) {
                m_StatusBarFont = TTF_OpenFont(path, 15);
                if (m_StatusBarFont != nullptr) {
                    break;
                }
            }
        }
        if (m_StatusBarFont == nullptr && !m_FontData.isEmpty()) {
            m_StatusBarFont = TTF_OpenFontRW(SDL_RWFromConstMem(m_FontData.constData(), m_FontData.size()), 1, 15);
        }
        if (m_StatusBarFont == nullptr) {
            return;
        }
    }

    QVector<SDL_Surface*> rendered;
    rendered.reserve(segments.size());
    int totalTextW = 0;
    int maxTextH = 0;
    const int segGap = 16;

    for (const StatusBarSegment& seg : segments) {
        if (seg.text.isEmpty()) {
            continue;
        }
        SDL_Surface* s = TTF_RenderUTF8_Blended(m_StatusBarFont, seg.text.toUtf8().constData(), seg.color);
        if (s != nullptr) {
            rendered.append(s);
            totalTextW += s->w;
            if (s->h > maxTextH) {
                maxTextH = s->h;
            }
        }
    }

    if (rendered.isEmpty()) {
        return;
    }

    totalTextW += segGap * (rendered.size() - 1);

    const int padX = 18;
    const int padY = 6;
    const int iconAreaW = 20; // Small M+ accent dot on the left
    const int barW = totalTextW + padX * 2 + iconAreaW;
    const int barH = std::max(30, maxTextH + padY * 2);

    SDL_Surface* bar = SDL_CreateRGBSurfaceWithFormat(0, barW, barH, 32, SDL_PIXELFORMAT_ABGR8888);
    if (bar == nullptr) {
        for (SDL_Surface* s : rendered) SDL_FreeSurface(s);
        return;
    }

    SDL_SetSurfaceBlendMode(bar, SDL_BLENDMODE_NONE);
    SDL_FillRect(bar, nullptr, 0);

    // Anti-aliased rounded pill backdrop (Moonlight V+ style)
    const float radius = 8.0f;
    const float halfW = barW * 0.5f;
    const float halfH = barH * 0.5f;
    const float cx = halfW;
    const float cy = halfH;

    for (int y = 0; y < barH; y++) {
        Uint32* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(bar->pixels) + y * bar->pitch);
        float qy = std::fabs((y + 0.5f) - cy) - (halfH - radius);
        for (int x = 0; x < barW; x++) {
            float qx = std::fabs((x + 0.5f) - cx) - (halfW - radius);
            float dx = std::max(qx, 0.0f);
            float dy = std::max(qy, 0.0f);
            float dist = std::sqrt(dx * dx + dy * dy) + std::min(std::max(qx, qy), 0.0f) - radius;
            float cov = std::clamp(0.5f - dist, 0.0f, 1.0f);
            if (cov <= 0.0f) {
                continue;
            }
            float innerCov = std::clamp(0.5f - (dist + 1.0f), 0.0f, 1.0f);
            if (innerCov > 0.5f) {
                row[x] = SDL_MapRGBA(bar->format, 22, 26, 36, static_cast<Uint8>(198 * cov));
            }
            else {
                row[x] = SDL_MapRGBA(bar->format, 100, 116, 139, static_cast<Uint8>(165 * cov));
            }
        }
    }

    // Small warm moon/orb accent on the left like Moonlight V+
    const float orbCx = padX + 5.0f;
    const float orbCy = barH * 0.5f;
    const float orbR = 5.5f;
    for (int y = std::max(0, static_cast<int>(orbCy - orbR - 2)); y <= std::min(barH - 1, static_cast<int>(orbCy + orbR + 2)); y++) {
        Uint32* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(bar->pixels) + y * bar->pitch);
        float dy = (y + 0.5f) - orbCy;
        for (int x = std::max(0, static_cast<int>(orbCx - orbR - 2)); x <= std::min(barW - 1, static_cast<int>(orbCx + orbR + 2)); x++) {
            float dx = (x + 0.5f) - orbCx;
            float d = std::sqrt(dx * dx + dy * dy) - orbR;
            float cov = std::clamp(0.5f - d, 0.0f, 1.0f);
            if (cov > 0.1f) {
                row[x] = SDL_MapRGBA(bar->format, 251, 191, 36, static_cast<Uint8>(245 * cov));
            }
        }
    }

    int curX = padX + iconAreaW;
    for (int i = 0; i < rendered.size(); i++) {
        SDL_Surface* s = rendered[i];
        SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
        SDL_Rect dst = { curX, (barH - s->h) / 2, s->w, s->h };
        SDL_BlitSurface(s, nullptr, bar, &dst);
        curX += s->w + segGap;
        SDL_FreeSurface(s);
    }

    m_Overlays[type].topCenter = true;
    setCustomOverlaySurface(type, bar);
}

SDL_Color OverlayManager::getOverlayColor(OverlayType type)
{
    return m_Overlays[type].color;
}

void OverlayManager::setOverlayRenderer(IOverlayRenderer* renderer)
{
    QWriteLocker lock(&m_OverlayRendererLock);
    m_Renderer = renderer;
}

void OverlayManager::notifyOverlayUpdated(OverlayType type)
{
    QReadLocker lock(&m_OverlayRendererLock);

    if (m_Renderer == nullptr) {
        return;
    }

    // Construct the required font to render the overlay
    if (m_Overlays[type].font == nullptr) {
        if (m_FontData.isEmpty()) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                         "SDL overlay font failed to load");
            return;
        }

        // m_FontData must stay around until the font is closed
        m_Overlays[type].font = TTF_OpenFontRW(SDL_RWFromConstMem(m_FontData.constData(), m_FontData.size()),
                                               1,
                                               m_Overlays[type].fontSize);
        if (m_Overlays[type].font == nullptr) {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                        "TTF_OpenFont() failed: %s",
                        TTF_GetError());

            // Can't proceed without a font
            return;
        }
    }

    // Exchange the old surface with the new one
    SDL_Surface* oldSurface = (SDL_Surface*)SDL_AtomicSetPtr(
        (void**)&m_Overlays[type].surface,
        m_Overlays[type].enabled ?
            // The _Wrapped variant is required for line breaks to work
            RenderTextOutlinedWrapped(m_Overlays[type].font,
                                      m_Overlays[type].text,
                                      m_Overlays[type].color,
                                      {0, 0, 0, 255},
                                      4,
                                      1024)
            : nullptr);

    // Notify the renderer
    m_Renderer->notifyOverlayUpdated(type);

    // Free the old surface
    if (oldSurface != nullptr) {
        SDL_FreeSurface(oldSurface);
    }
}

SDL_Surface* OverlayManager::RenderTextOutlinedWrapped(TTF_Font* font, const char* text, SDL_Color textColor, SDL_Color outlineColor, int outlineWidth, int wrapWidth) {
    if (text == nullptr || text[0] == '\0') {
        return nullptr;
    }

    int oldOutline = TTF_GetFontOutline(font);
    TTF_SetFontOutline(font, outlineWidth);

    // Verify that the string won't require wrapping (which could cause the outline and the text
    // to diverge due to different wrapping positions).
    //
    // FIXME: We do this rather than just disabling wrapping entirely (wrapWidth = 0) because we
    // need further testing to ensure that all renderers can handle non-NPOT overlay textures.
    for (const QString& line : QString(text).split('\n')) {
        int extent, count;
        if (TTF_MeasureUTF8(font, line.toUtf8(), wrapWidth, &extent, &count) == 0 && count < line.size()) {
            // If it requires wrapping, render it without the outline
            TTF_SetFontOutline(font, oldOutline);
            return TTF_RenderUTF8_Blended_Wrapped(font, text, textColor, wrapWidth);
        }
    }

    // Draw text twice, but outline is a bit bigger
    auto outlineSurface = TTF_RenderUTF8_Blended_Wrapped(font, text, outlineColor, wrapWidth);
    TTF_SetFontOutline(font, 0);
    auto textSurface = TTF_RenderUTF8_Blended_Wrapped(font, text, textColor, wrapWidth);
    TTF_SetFontOutline(font, oldOutline);

    if (outlineSurface == nullptr || textSurface == nullptr) {
        SDL_FreeSurface(outlineSurface);
        SDL_FreeSurface(textSurface);
        return nullptr;
    }

    // Merge the texts
    SDL_Rect dst = { outlineWidth, outlineWidth, textSurface->w, textSurface->h };
    SDL_BlitSurface(textSurface, nullptr, outlineSurface, &dst);

    SDL_FreeSurface(textSurface);

    // Wrap text surface with a semi-transparent dark backdrop for high legibility
    const int padX = 14;
    const int padY = 10;
    SDL_Surface* panel = SDL_CreateRGBSurfaceWithFormat(
        0,
        outlineSurface->w + padX * 2,
        outlineSurface->h + padY * 2,
        32,
        SDL_PIXELFORMAT_ABGR8888);
    if (panel != nullptr) {
        SDL_SetSurfaceBlendMode(panel, SDL_BLENDMODE_NONE);
        SDL_FillRect(panel, nullptr, SDL_MapRGBA(panel->format, 18, 22, 32, 210));
        // Subtle 2px accent border
        SDL_Rect topBorder = { 0, 0, panel->w, 2 };
        SDL_Rect bottomBorder = { 0, panel->h - 2, panel->w, 2 };
        SDL_Rect leftBorder = { 0, 0, 2, panel->h };
        SDL_Rect rightBorder = { panel->w - 2, 0, 2, panel->h };
        Uint32 borderColor = SDL_MapRGBA(panel->format, 88, 166, 255, 220);
        SDL_FillRect(panel, &topBorder, borderColor);
        SDL_FillRect(panel, &bottomBorder, borderColor);
        SDL_FillRect(panel, &leftBorder, borderColor);
        SDL_FillRect(panel, &rightBorder, borderColor);

        SDL_SetSurfaceBlendMode(outlineSurface, SDL_BLENDMODE_BLEND);
        SDL_Rect textDst = { padX, padY, outlineSurface->w, outlineSurface->h };
        SDL_BlitSurface(outlineSurface, nullptr, panel, &textDst);
        SDL_FreeSurface(outlineSurface);
        return panel;
    }

    return outlineSurface;
}


