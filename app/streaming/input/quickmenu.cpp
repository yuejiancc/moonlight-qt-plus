#include "quickmenu.h"
#include "input.h"
#include "streaming/session.h"
#include "path.h"

#include <QFile>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

inline Uint8 clampU8(int v)
{
    return static_cast<Uint8>(v < 0 ? 0 : (v > 255 ? 255 : v));
}

inline void blendPixel(SDL_Surface* surface, int x, int y, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    if (x < 0 || y < 0 || x >= surface->w || y >= surface->h || a == 0) {
        return;
    }

    Uint32* pixels = reinterpret_cast<Uint32*>(static_cast<Uint8*>(surface->pixels) + y * surface->pitch);
    Uint32 dst = pixels[x];

    Uint8 dr, dg, db, da;
    SDL_GetRGBA(dst, surface->format, &dr, &dg, &db, &da);

    if (a == 255 || da == 0) {
        pixels[x] = SDL_MapRGBA(surface->format, r, g, b, a);
        return;
    }

    float sa = a / 255.0f;
    float invSa = 1.0f - sa;
    float daf = da / 255.0f;
    float outA = sa + daf * invSa;

    if (outA <= 0.0001f) {
        pixels[x] = 0;
        return;
    }

    Uint8 outR = clampU8(static_cast<int>((r * sa + dr * daf * invSa) / outA + 0.5f));
    Uint8 outG = clampU8(static_cast<int>((g * sa + dg * daf * invSa) / outA + 0.5f));
    Uint8 outB = clampU8(static_cast<int>((b * sa + db * daf * invSa) / outA + 0.5f));
    Uint8 outAlpha = clampU8(static_cast<int>(outA * 255.0f + 0.5f));

    pixels[x] = SDL_MapRGBA(surface->format, outR, outG, outB, outAlpha);
}

void drawRoundedRect(SDL_Surface* surface, const SDL_Rect& rect, float radius,
                     SDL_Color fillColor, SDL_Color borderColor, float borderWidth = 0.0f)
{
    float halfW = rect.w * 0.5f;
    float halfH = rect.h * 0.5f;
    float cx = rect.x + halfW;
    float cy = rect.y + halfH;
    float r = std::min(radius, std::min(halfW, halfH));

    int x0 = std::max(0, rect.x - 1);
    int y0 = std::max(0, rect.y - 1);
    int x1 = std::min(surface->w - 1, rect.x + rect.w + 1);
    int y1 = std::min(surface->h - 1, rect.y + rect.h + 1);

    for (int y = y0; y <= y1; y++) {
        float py = (y + 0.5f) - cy;
        float qy = std::fabs(py) - (halfH - r);
        for (int x = x0; x <= x1; x++) {
            float px = (x + 0.5f) - cx;
            float qx = std::fabs(px) - (halfW - r);

            float dx = std::max(qx, 0.0f);
            float dy = std::max(qy, 0.0f);
            float dist = std::sqrt(dx * dx + dy * dy) + std::min(std::max(qx, qy), 0.0f) - r;

            // Smooth anti-aliased edge
            float outerCov = std::clamp(0.5f - dist, 0.0f, 1.0f);
            if (outerCov <= 0.0f) {
                continue;
            }

            if (borderWidth > 0.0f) {
                float innerCov = std::clamp(0.5f - (dist + borderWidth), 0.0f, 1.0f);
                float borderCov = std::max(0.0f, outerCov - innerCov);
                if (innerCov > 0.0f) {
                    blendPixel(surface, x, y, fillColor.r, fillColor.g, fillColor.b,
                               clampU8(static_cast<int>(fillColor.a * innerCov)));
                }
                if (borderCov > 0.0f) {
                    blendPixel(surface, x, y, borderColor.r, borderColor.g, borderColor.b,
                               clampU8(static_cast<int>(borderColor.a * borderCov)));
                }
            }
            else {
                blendPixel(surface, x, y, fillColor.r, fillColor.g, fillColor.b,
                           clampU8(static_cast<int>(fillColor.a * outerCov)));
            }
        }
    }
}

void drawCircle(SDL_Surface* surface, float cx, float cy, float radius,
                SDL_Color fillColor, SDL_Color borderColor, float borderWidth = 0.0f)
{
    int x0 = std::max(0, static_cast<int>(std::floor(cx - radius - 2)));
    int y0 = std::max(0, static_cast<int>(std::floor(cy - radius - 2)));
    int x1 = std::min(surface->w - 1, static_cast<int>(std::ceil(cx + radius + 2)));
    int y1 = std::min(surface->h - 1, static_cast<int>(std::ceil(cy + radius + 2)));

    for (int y = y0; y <= y1; y++) {
        float dy = (y + 0.5f) - cy;
        for (int x = x0; x <= x1; x++) {
            float dx = (x + 0.5f) - cx;
            float dist = std::sqrt(dx * dx + dy * dy) - radius;
            float outerCov = std::clamp(0.5f - dist, 0.0f, 1.0f);
            if (outerCov <= 0.0f) {
                continue;
            }

            if (borderWidth > 0.0f) {
                float innerCov = std::clamp(0.5f - (dist + borderWidth), 0.0f, 1.0f);
                float borderCov = std::max(0.0f, outerCov - innerCov);
                if (innerCov > 0.0f) {
                    blendPixel(surface, x, y, fillColor.r, fillColor.g, fillColor.b,
                               clampU8(static_cast<int>(fillColor.a * innerCov)));
                }
                if (borderCov > 0.0f) {
                    blendPixel(surface, x, y, borderColor.r, borderColor.g, borderColor.b,
                               clampU8(static_cast<int>(borderColor.a * borderCov)));
                }
            }
            else {
                blendPixel(surface, x, y, fillColor.r, fillColor.g, fillColor.b,
                           clampU8(static_cast<int>(fillColor.a * outerCov)));
            }
        }
    }
}

void drawText(SDL_Surface* dst, TTF_Font* font, const QString& text, SDL_Color color, int x, int y, bool centerX = false, bool centerY = false)
{
    if (font == nullptr || text.isEmpty()) {
        return;
    }

    SDL_Surface* txt = TTF_RenderUTF8_Blended(font, text.toUtf8().constData(), color);
    if (txt == nullptr) {
        return;
    }

    SDL_Rect r = { x, y, txt->w, txt->h };
    if (centerX) {
        r.x -= txt->w / 2;
    }
    if (centerY) {
        r.y -= txt->h / 2;
    }

    SDL_SetSurfaceBlendMode(txt, SDL_BLENDMODE_BLEND);
    SDL_BlitSurface(txt, nullptr, dst, &r);
    SDL_FreeSurface(txt);
}

TTF_Font* openBestUiFont(int ptSize, const QByteArray& fallbackData)
{
    static const char* kSystemFontCandidates[] = {
#if defined(Q_OS_WIN32)
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
#elif defined(Q_OS_DARWIN)
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
#endif
    };

    for (const char* path : kSystemFontCandidates) {
        if (QFile::exists(QString::fromUtf8(path))) {
            TTF_Font* f = TTF_OpenFont(path, ptSize);
            if (f != nullptr) {
                return f;
            }
        }
    }

    if (!fallbackData.isEmpty()) {
        return TTF_OpenFontRW(SDL_RWFromConstMem(fallbackData.constData(), fallbackData.size()), 1, ptSize);
    }

    return nullptr;
}

static const QuickMenu::ActionId kNavigableActions[] = {
    QuickMenu::ActionToggleMute,
    QuickMenu::ActionVolumeSlider,
    QuickMenu::ActionToggleStats,
    QuickMenu::ActionToggleMouseMode,
    QuickMenu::ActionToggleFullscreen,
    QuickMenu::ActionToggleGrab,
    QuickMenu::ActionSendWinD,
    QuickMenu::ActionSendAltTab,
    QuickMenu::ActionPasteClipboard,
    QuickMenu::ActionDisconnect,
    QuickMenu::ActionQuitApp
};

} // namespace

QuickMenu::QuickMenu(SdlInputHandler* inputHandler)
    : m_InputHandler(inputHandler),
      m_ShowFloatingBall(true),
      m_Open(false),
      m_WasCaptureActiveBeforeOpen(false),
      m_BallHovered(false),
      m_DraggingVolume(false),
      m_DraggingWidget(false),
      m_DragMoved(false),
      m_DragStartWinX(0),
      m_DragStartWinY(0),
      m_DragStartPosX(0),
      m_DragStartPosY(0),
      m_HasCustomPos(false),
      m_PosX(0),
      m_PosY(0),
      m_HoveredAction(ActionNone),
      m_SelectedIndex(0),
      m_PendingWidth(1920),
      m_PendingHeight(1080),
      m_PendingFps(60),
      m_PendingBitrateKbps(20000),
      m_PendingHdr(false),
      m_PendingYuv444(false),
      m_StreamSettingsDirty(false),
      m_SurfaceWidth(0),
      m_SurfaceHeight(0),
      m_VolumeTrackRect{0, 0, 0, 0},
      m_FallbackFontData(Path::readDataFile("ModeSeven.ttf")),
      m_FontTitle(nullptr),
      m_FontBody(nullptr),
      m_FontSmall(nullptr),
      m_FontBall(nullptr)
{
}

QuickMenu::~QuickMenu()
{
    if (m_FontTitle) TTF_CloseFont(m_FontTitle);
    if (m_FontBody) TTF_CloseFont(m_FontBody);
    if (m_FontSmall) TTF_CloseFont(m_FontSmall);
    if (m_FontBall) TTF_CloseFont(m_FontBall);
}

void QuickMenu::ensureFontsLoaded()
{
    if (TTF_WasInit() == 0) {
        if (TTF_Init() != 0) {
            return;
        }
    }

    if (!m_FontTitle) m_FontTitle = openBestUiFont(18, m_FallbackFontData);
    if (!m_FontBody)  m_FontBody  = openBestUiFont(14, m_FallbackFontData);
    if (!m_FontSmall) m_FontSmall = openBestUiFont(12, m_FallbackFontData);
    if (!m_FontBall)  m_FontBall  = openBestUiFont(16, m_FallbackFontData);
}

void QuickMenu::initialize(bool showFloatingBall)
{
    m_ShowFloatingBall = showFloatingBall;
    m_Open = false;
    m_BallHovered = false;
    m_HoveredAction = ActionNone;
    m_DraggingVolume = false;

    if (m_ShowFloatingBall) {
        renderFloatingBall();
    }
}

void QuickMenu::open()
{
    if (m_Open) {
        return;
    }

    m_Open = true;
    m_HoveredAction = ActionNone;
    m_DraggingVolume = false;
    m_SelectedIndex = 0;

    loadPendingStreamSettings();

    m_InputHandler->raiseAllKeys();

    // Release relative mouse lock so the user can freely click controls in the menu
    m_WasCaptureActiveBeforeOpen = m_InputHandler->isCaptureActive();
    if (m_WasCaptureActiveBeforeOpen && SDL_GetRelativeMouseMode()) {
        m_InputHandler->setCaptureActive(false);
    }
    SDL_ShowCursor(SDL_ENABLE);

    renderPanel();
}

void QuickMenu::close()
{
    if (!m_Open) {
        return;
    }

    m_Open = false;
    m_HoveredAction = ActionNone;
    m_DraggingVolume = false;

    if (m_WasCaptureActiveBeforeOpen && !m_InputHandler->isCaptureActive()) {
        m_InputHandler->setCaptureActive(true);
    }

    if (m_ShowFloatingBall) {
        renderFloatingBall();
    }
    else if (Session::get() != nullptr) {
        Session::get()->getOverlayManager().setCustomOverlaySurface(Overlay::OverlayStatusUpdate, nullptr);
        m_SurfaceWidth = 0;
        m_SurfaceHeight = 0;
        m_Controls.clear();
    }
}

void QuickMenu::toggle()
{
    if (m_Open) {
        close();
    }
    else {
        open();
    }
}

void QuickMenu::refresh()
{
    if (m_Open) {
        renderPanel();
    }
    else if (m_ShowFloatingBall) {
        renderFloatingBall();
    }
}

void QuickMenu::renderFloatingBall()
{
    if (Session::get() == nullptr) {
        return;
    }

    ensureFontsLoaded();

    // Bottom-left docked floating ball (54x54 circle inside 82x82 transparent canvas with bottom-left margin)
    const int canvasW = 82;
    const int canvasH = 82;
    const int margin = 14;
    const float radius = 26.0f;
    const float cx = margin + radius;
    const float cy = canvasH - margin - radius;

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, canvasW, canvasH, 32, SDL_PIXELFORMAT_ABGR8888);
    if (surf == nullptr) {
        return;
    }

    SDL_SetSurfaceBlendMode(surf, SDL_BLENDMODE_NONE);
    SDL_FillRect(surf, nullptr, 0);

    // Subtle outer glow
    SDL_Color glowColor = m_BallHovered ? SDL_Color{59, 130, 246, 95} : SDL_Color{59, 130, 246, 45};
    drawCircle(surf, cx, cy, radius + 4.0f, glowColor, {0, 0, 0, 0}, 0.0f);

    // Main floating orb
    SDL_Color fill = m_BallHovered ? SDL_Color{37, 99, 235, 242} : SDL_Color{22, 29, 44, 195};
    SDL_Color border = m_BallHovered ? SDL_Color{147, 197, 253, 255} : SDL_Color{96, 165, 250, 200};
    drawCircle(surf, cx, cy, radius, fill, border, 2.0f);

    // Crisp "M+" emblem centered inside the orb
    SDL_Color textColor = m_BallHovered ? SDL_Color{255, 255, 255, 255} : SDL_Color{226, 236, 255, 235};
    drawText(surf, m_FontBall, "M+", textColor, static_cast<int>(cx), static_cast<int>(cy), true, true);

    m_SurfaceWidth = canvasW;
    m_SurfaceHeight = canvasH;
    m_Controls.clear();
    m_Controls.append({
        ActionFloatingBall,
        SDL_Rect{ margin - 2, canvasH - margin - static_cast<int>(radius * 2) - 2,
                  static_cast<int>(radius * 2) + 4, static_cast<int>(radius * 2) + 4 }
    });

    if (m_HasCustomPos) {
        Session::get()->getOverlayManager().setOverlayPosition(Overlay::OverlayStatusUpdate, m_PosX, m_PosY, true);
    }
    Session::get()->getOverlayManager().setCustomOverlaySurface(Overlay::OverlayStatusUpdate, surf);
}

void QuickMenu::renderPanel()
{
    if (Session::get() == nullptr) {
        return;
    }

    ensureFontsLoaded();

    const int margin = 16;
    const int panelW = 368;
    const int panelH = 568;
    const int canvasW = panelW + margin * 2;
    const int canvasH = panelH + margin * 2;

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, canvasW, canvasH, 32, SDL_PIXELFORMAT_ABGR8888);
    if (surf == nullptr) {
        return;
    }

    SDL_SetSurfaceBlendMode(surf, SDL_BLENDMODE_NONE);
    SDL_FillRect(surf, nullptr, 0);

    m_Controls.clear();

    const SDL_Rect card = { margin, margin, panelW, panelH };
    // Soft shadow
    SDL_Rect shadow = { margin + 2, margin + 4, panelW, panelH };
    drawRoundedRect(surf, shadow, 16.0f, {0, 0, 0, 110}, {0, 0, 0, 0}, 0.0f);

    // Main frosted dark glass panel
    drawRoundedRect(surf, card, 16.0f, {17, 22, 33, 238}, {76, 130, 215, 210}, 1.5f);

    const int pad = 18;
    const int contentX = card.x + pad;
    const int contentW = card.w - pad * 2;
    int curY = card.y + 16;

    // --- Header (draggable) ---
    drawText(surf, m_FontTitle, "Moonlight Plus", {241, 245, 249, 255}, contentX, curY);
    drawText(surf, m_FontSmall, "Drag header to move", {148, 163, 184, 255}, contentX, curY + 22);

    // Close button (top-right circular button)
    SDL_Rect closeRect = { card.x + card.w - pad - 30, curY + 2, 30, 30 };
    bool closeHot = (m_HoveredAction == ActionClose);
    drawCircle(surf, closeRect.x + 15.0f, closeRect.y + 15.0f, 15.0f,
               closeHot ? SDL_Color{220, 38, 38, 220} : SDL_Color{38, 47, 66, 220},
               closeHot ? SDL_Color{252, 165, 165, 255} : SDL_Color{71, 85, 105, 180}, 1.2f);
    drawText(surf, m_FontBody, "X", {248, 250, 252, 255}, closeRect.x + 15, closeRect.y + 15, true, true);
    m_Controls.append({ ActionClose, closeRect });

    // Draggable header region (left of close button)
    SDL_Rect headerDragRect = { card.x, card.y, closeRect.x - card.x - 6, 62 };
    m_Controls.append({ ActionDragHeader, headerDragRect });

    curY += 50;

    // --- Audio Card ---
    int vol = Session::get()->getAudioVolume();
    bool muted = Session::get()->isUserAudioMuted();

    SDL_Rect audioCard = { contentX, curY, contentW, 74 };
    drawRoundedRect(surf, audioCard, 12.0f, {26, 33, 49, 230}, {51, 65, 85, 180}, 1.0f);

    drawText(surf, m_FontSmall, "STREAM AUDIO", {148, 163, 184, 255}, audioCard.x + 12, audioCard.y + 10);
    QString volLabel = muted ? QString("MUTED (%1%)").arg(vol) : QString("%1%").arg(vol);
    SDL_Color volLabelColor = muted ? SDL_Color{248, 113, 113, 255} : SDL_Color{96, 165, 250, 255};
    drawText(surf, m_FontBody, volLabel, volLabelColor, audioCard.x + audioCard.w - 86, audioCard.y + 8);

    // Mute pill button
    SDL_Rect muteRect = { audioCard.x + 12, audioCard.y + 34, 68, 28 };
    bool muteHot = (m_HoveredAction == ActionToggleMute || kNavigableActions[m_SelectedIndex] == ActionToggleMute);
    drawRoundedRect(surf, muteRect, 8.0f,
                    muted ? SDL_Color{220, 38, 38, 225} : (muteHot ? SDL_Color{51, 65, 85, 240} : SDL_Color{38, 48, 68, 230}),
                    muteHot ? SDL_Color{147, 197, 253, 255} : SDL_Color{71, 85, 105, 180}, 1.2f);
    drawText(surf, m_FontSmall, muted ? "Unmute" : "Mute", {248, 250, 252, 255},
             muteRect.x + muteRect.w / 2, muteRect.y + muteRect.h / 2, true, true);
    m_Controls.append({ ActionToggleMute, muteRect });

    // Interactive volume slider track
    int trackX = muteRect.x + muteRect.w + 14;
    int trackW = (audioCard.x + audioCard.w - 14) - trackX;
    int trackY = muteRect.y + 11;
    SDL_Rect trackRect = { trackX, trackY, trackW, 6 };
    m_VolumeTrackRect = { trackX, muteRect.y, trackW, muteRect.h };
    m_Controls.append({ ActionVolumeSlider, m_VolumeTrackRect });

    drawRoundedRect(surf, trackRect, 3.0f, {51, 65, 85, 240}, {0, 0, 0, 0}, 0.0f);
    int fillW = std::max(6, static_cast<int>(trackW * (std::clamp(vol, 0, 200) / 200.0f)));
    SDL_Rect fillRect = { trackX, trackY, fillW, 6 };
    drawRoundedRect(surf, fillRect, 3.0f,
                    muted ? SDL_Color{148, 163, 184, 220} : SDL_Color{59, 130, 246, 255},
                    {0, 0, 0, 0}, 0.0f);

    float thumbX = trackX + trackW * (std::clamp(vol, 0, 200) / 200.0f);
    bool sliderHot = (m_HoveredAction == ActionVolumeSlider || m_DraggingVolume || kNavigableActions[m_SelectedIndex] == ActionVolumeSlider);
    drawCircle(surf, thumbX, trackY + 3.0f, sliderHot ? 9.0f : 7.5f,
               {248, 250, 252, 255},
               sliderHot ? SDL_Color{59, 130, 246, 255} : SDL_Color{96, 165, 250, 220}, 2.0f);

    curY += 86;

    // --- Stream Settings Card (Resolution / FPS / Bitrate / HDR / YUV444) ---
    SDL_Rect streamCard = { contentX, curY, contentW, 148 };
    drawRoundedRect(surf, streamCard, 12.0f, {26, 33, 49, 230}, {51, 65, 85, 180}, 1.0f);

    drawText(surf, m_FontSmall, "STREAM SETTINGS", {148, 163, 184, 255}, streamCard.x + 12, streamCard.y + 8);

    auto drawStepperRow = [&](int rowY, const QString& label, const QString& valText, ActionId prevId, ActionId nextId) {
        drawText(surf, m_FontSmall, label, {203, 213, 225, 255}, streamCard.x + 12, rowY + 5);

        int btnW = 28;
        int btnH = 24;
        int nextX = streamCard.x + streamCard.w - 12 - btnW;
        int valW = 114;
        int prevX = nextX - valW - btnW;

        SDL_Rect prevRect = { prevX, rowY, btnW, btnH };
        SDL_Rect nextRect = { nextX, rowY, btnW, btnH };

        bool prevHot = (m_HoveredAction == prevId);
        bool nextHot = (m_HoveredAction == nextId);

        drawRoundedRect(surf, prevRect, 6.0f,
                        prevHot ? SDL_Color{59, 130, 246, 240} : SDL_Color{38, 48, 68, 235},
                        prevHot ? SDL_Color{147, 197, 253, 255} : SDL_Color{71, 85, 105, 190}, 1.0f);
        drawText(surf, m_FontBody, "<", {248, 250, 252, 255}, prevRect.x + btnW / 2, prevRect.y + btnH / 2, true, true);
        m_Controls.append({ prevId, prevRect });

        drawText(surf, m_FontSmall, valText, {241, 245, 249, 255}, prevX + btnW + valW / 2, rowY + btnH / 2, true, true);

        drawRoundedRect(surf, nextRect, 6.0f,
                        nextHot ? SDL_Color{59, 130, 246, 240} : SDL_Color{38, 48, 68, 235},
                        nextHot ? SDL_Color{147, 197, 253, 255} : SDL_Color{71, 85, 105, 190}, 1.0f);
        drawText(surf, m_FontBody, ">", {248, 250, 252, 255}, nextRect.x + btnW / 2, nextRect.y + btnH / 2, true, true);
        m_Controls.append({ nextId, nextRect });
    };

    drawStepperRow(streamCard.y + 28, "Resolution",
                   QString("%1x%2").arg(m_PendingWidth).arg(m_PendingHeight),
                   ActionResPrev, ActionResNext);
    drawStepperRow(streamCard.y + 56, "Refresh Rate",
                   QString("%1 FPS").arg(m_PendingFps),
                   ActionFpsPrev, ActionFpsNext);
    QString bitrateLabel = QString("%1 Mbps").arg(m_PendingBitrateKbps / 1000.0, 0, 'f', m_PendingBitrateKbps % 1000 == 0 ? 0 : 1);
    int liveBitrateState = Session::get() ? Session::get()->getLiveBitrateState() : 0;
    QString bitrateTitle = (liveBitrateState == 1) ? "Bitrate (Live)" : "Bitrate";
    drawStepperRow(streamCard.y + 84, bitrateTitle,
                   bitrateLabel,
                   ActionBitratePrev, ActionBitrateNext);

    // HDR + YUV444 + Apply & Reconnect row
    int optY = streamCard.y + 114;
    int optH = 26;
    SDL_Rect hdrRect = { streamCard.x + 12, optY, 72, optH };
    bool hdrHot = (m_HoveredAction == ActionToggleHdr);
    drawRoundedRect(surf, hdrRect, 7.0f,
                    m_PendingHdr ? SDL_Color{29, 78, 216, 235} : (hdrHot ? SDL_Color{51, 65, 85, 240} : SDL_Color{38, 48, 68, 230}),
                    hdrHot ? SDL_Color{147, 197, 253, 255} : (m_PendingHdr ? SDL_Color{96, 165, 250, 220} : SDL_Color{71, 85, 105, 180}), 1.0f);
    drawText(surf, m_FontSmall, m_PendingHdr ? "HDR ON" : "HDR OFF", {248, 250, 252, 255},
             hdrRect.x + hdrRect.w / 2, hdrRect.y + hdrRect.h / 2, true, true);
    m_Controls.append({ ActionToggleHdr, hdrRect });

    SDL_Rect yuvRect = { hdrRect.x + hdrRect.w + 6, optY, 78, optH };
    bool yuvHot = (m_HoveredAction == ActionToggleYuv444);
    drawRoundedRect(surf, yuvRect, 7.0f,
                    m_PendingYuv444 ? SDL_Color{29, 78, 216, 235} : (yuvHot ? SDL_Color{51, 65, 85, 240} : SDL_Color{38, 48, 68, 230}),
                    yuvHot ? SDL_Color{147, 197, 253, 255} : (m_PendingYuv444 ? SDL_Color{96, 165, 250, 220} : SDL_Color{71, 85, 105, 180}), 1.0f);
    drawText(surf, m_FontSmall, m_PendingYuv444 ? "4:4:4 ON" : "4:4:4", {248, 250, 252, 255},
             yuvRect.x + yuvRect.w / 2, yuvRect.y + yuvRect.h / 2, true, true);
    m_Controls.append({ ActionToggleYuv444, yuvRect });

    int applyX = yuvRect.x + yuvRect.w + 8;
    int applyW = (streamCard.x + streamCard.w - 12) - applyX;
    SDL_Rect applyRect = { applyX, optY, applyW, optH };
    bool applyHot = (m_HoveredAction == ActionApplyReconnect);
    SDL_Color applyBg = m_StreamSettingsDirty
        ? (applyHot ? SDL_Color{22, 163, 74, 250} : SDL_Color{21, 128, 61, 240})
        : (applyHot ? SDL_Color{51, 65, 85, 240} : SDL_Color{38, 48, 68, 225});
    SDL_Color applyBd = m_StreamSettingsDirty
        ? SDL_Color{134, 239, 172, 255}
        : (applyHot ? SDL_Color{147, 197, 253, 255} : SDL_Color{71, 85, 105, 180});
    drawRoundedRect(surf, applyRect, 7.0f, applyBg, applyBd, m_StreamSettingsDirty ? 1.5f : 1.0f);
    drawText(surf, m_FontSmall, m_StreamSettingsDirty ? "Apply & Reconnect *" : "Apply & Reconnect",
             {255, 255, 255, 255}, applyRect.x + applyRect.w / 2, applyRect.y + applyRect.h / 2, true, true);
    m_Controls.append({ ActionApplyReconnect, applyRect });

    curY += 158;

    // --- 2x2 Quick Toggle Tiles ---
    bool statsOn = Session::get()->getOverlayManager().isOverlayEnabled(Overlay::OverlayDebug);
    bool absMouse = m_InputHandler->isAbsoluteMouseMode();
    bool isFull = Session::get()->isFullScreen();
    bool isGrab = m_InputHandler->isCaptureActive();

    struct TileSpec {
        ActionId id;
        QString title;
        QString sub;
        bool active;
    };

    const TileSpec tiles[4] = {
        { ActionToggleStats, "Stats HUD", statsOn ? "ON" : "OFF", statsOn },
        { ActionToggleMouseMode, "Mouse Mode", absMouse ? "Absolute" : "Relative", absMouse },
        { ActionToggleFullscreen, "Display", isFull ? "Fullscreen" : "Windowed", isFull },
        { ActionToggleGrab, "Input Grab", isGrab ? "Captured" : "Free", isGrab }
    };

    const int gap = 10;
    const int tileW = (contentW - gap) / 2;
    const int tileH = 54;

    for (int i = 0; i < 4; i++) {
        int col = i % 2;
        int row = i / 2;
        SDL_Rect r = { contentX + col * (tileW + gap), curY + row * (tileH + gap), tileW, tileH };
        bool hot = (m_HoveredAction == tiles[i].id || kNavigableActions[m_SelectedIndex] == tiles[i].id);

        SDL_Color bg = tiles[i].active
            ? (hot ? SDL_Color{37, 99, 235, 245} : SDL_Color{29, 78, 216, 225})
            : (hot ? SDL_Color{45, 56, 78, 240} : SDL_Color{30, 38, 56, 225});
        SDL_Color bd = hot
            ? SDL_Color{147, 197, 253, 255}
            : (tiles[i].active ? SDL_Color{96, 165, 250, 210} : SDL_Color{55, 68, 92, 180});

        drawRoundedRect(surf, r, 10.0f, bg, bd, hot ? 1.8f : 1.0f);
        drawText(surf, m_FontBody, tiles[i].title, {248, 250, 252, 255}, r.x + 12, r.y + 9);
        drawText(surf, m_FontSmall, tiles[i].sub,
                 tiles[i].active ? SDL_Color{219, 234, 254, 255} : SDL_Color{148, 163, 184, 255},
                 r.x + 12, r.y + 30);

        m_Controls.append({ tiles[i].id, r });
    }

    curY += tileH * 2 + gap + 12;

    // --- Host Shortcuts Row (4 pills: Win+D / Alt+Tab / Paste / Lock Pad) ---
    drawText(surf, m_FontSmall, "HOST SHORTCUTS & TOUCHPAD", {148, 163, 184, 255}, contentX, curY);
    curY += 20;

    bool padLocked = m_InputHandler->isLocalTouchpadGesturesDisabled();
    struct PillSpec { ActionId id; QString label; bool active; };
    const PillSpec pills[4] = {
        { ActionSendWinD, "Win+D", false },
        { ActionSendAltTab, "Alt+Tab", false },
        { ActionPasteClipboard, "Paste", false },
        { ActionToggleLocalGestures, padLocked ? "Pad Locked" : "Lock Pad", padLocked }
    };

    const int pillGap = 6;
    const int pillW = (contentW - pillGap * 3) / 4;
    const int pillH = 34;

    for (int i = 0; i < 4; i++) {
        SDL_Rect r = { contentX + i * (pillW + pillGap), curY, pillW, pillH };
        bool hot = (m_HoveredAction == pills[i].id || kNavigableActions[m_SelectedIndex] == pills[i].id);
        SDL_Color bg = pills[i].active
            ? (hot ? SDL_Color{37, 99, 235, 245} : SDL_Color{29, 78, 216, 230})
            : (hot ? SDL_Color{51, 65, 85, 245} : SDL_Color{30, 38, 56, 230});
        SDL_Color bd = hot
            ? SDL_Color{147, 197, 253, 255}
            : (pills[i].active ? SDL_Color{96, 165, 250, 220} : SDL_Color{62, 76, 102, 190});
        drawRoundedRect(surf, r, 9.0f, bg, bd, hot ? 1.6f : 1.0f);
        drawText(surf, m_FontSmall, pills[i].label, {241, 245, 249, 255},
                 r.x + r.w / 2, r.y + r.h / 2, true, true);
        m_Controls.append({ pills[i].id, r });
    }

    curY += pillH + 14;

    // --- Bottom Session Actions ---
    const int actW = (contentW - gap) / 2;
    const int actH = 38;

    SDL_Rect discRect = { contentX, curY, actW, actH };
    bool discHot = (m_HoveredAction == ActionDisconnect || kNavigableActions[m_SelectedIndex] == ActionDisconnect);
    drawRoundedRect(surf, discRect, 10.0f,
                    discHot ? SDL_Color{71, 85, 105, 245} : SDL_Color{45, 55, 72, 235},
                    discHot ? SDL_Color{203, 213, 225, 255} : SDL_Color{90, 105, 128, 190}, 1.2f);
    drawText(surf, m_FontBody, "Disconnect", {248, 250, 252, 255},
             discRect.x + discRect.w / 2, discRect.y + discRect.h / 2, true, true);
    m_Controls.append({ ActionDisconnect, discRect });

    SDL_Rect quitRect = { contentX + actW + gap, curY, actW, actH };
    bool quitHot = (m_HoveredAction == ActionQuitApp || kNavigableActions[m_SelectedIndex] == ActionQuitApp);
    drawRoundedRect(surf, quitRect, 10.0f,
                    quitHot ? SDL_Color{220, 38, 38, 250} : SDL_Color{185, 28, 28, 230},
                    quitHot ? SDL_Color{254, 202, 202, 255} : SDL_Color{248, 113, 113, 200}, 1.2f);
    drawText(surf, m_FontBody, "Quit Host App", {255, 255, 255, 255},
             quitRect.x + quitRect.w / 2, quitRect.y + quitRect.h / 2, true, true);
    m_Controls.append({ ActionQuitApp, quitRect });

    // Footer tip
    drawText(surf, m_FontSmall, "Click outside or press Esc to close", {100, 116, 139, 255},
             card.x + card.w / 2, card.y + card.h - 14, true, true);

    m_SurfaceWidth = canvasW;
    m_SurfaceHeight = canvasH;
    if (m_HasCustomPos) {
        Session::get()->getOverlayManager().setOverlayPosition(Overlay::OverlayStatusUpdate, m_PosX, m_PosY, true);
    }
    Session::get()->getOverlayManager().setCustomOverlaySurface(Overlay::OverlayStatusUpdate, surf);
}

void QuickMenu::getOverlayOrigin(SDL_Window* window, int& outOriginX, int& outOriginY, int& outDrawW, int& outDrawH) const
{
    int winW = 0, winH = 0;
    SDL_GetWindowSize(window, &winW, &winH);
    outDrawW = winW;
    outDrawH = winH;
    SDL_GL_GetDrawableSize(window, &outDrawW, &outDrawH);
    if (outDrawW <= 0 || outDrawH <= 0) {
        outDrawW = winW;
        outDrawH = winH;
    }

    if (m_HasCustomPos) {
        outOriginX = std::clamp(m_PosX, 0, std::max(0, outDrawW - m_SurfaceWidth));
        outOriginY = std::clamp(m_PosY, 0, std::max(0, outDrawH - m_SurfaceHeight));
    }
    else {
        outOriginX = 0;
        outOriginY = std::max(0, outDrawH - m_SurfaceHeight);
    }
}

void QuickMenu::clampCustomPosition(SDL_Window* window)
{
    if (window == nullptr) {
        return;
    }
    int drawW = 0, drawH = 0, ox = 0, oy = 0;
    getOverlayOrigin(window, ox, oy, drawW, drawH);
    m_PosX = std::clamp(m_PosX, 0, std::max(0, drawW - m_SurfaceWidth));
    m_PosY = std::clamp(m_PosY, 0, std::max(0, drawH - m_SurfaceHeight));
}

bool QuickMenu::mapWindowToSurface(int winX, int winY, SDL_Window* window, int& outSurfX, int& outSurfY) const
{
    if (window == nullptr || m_SurfaceWidth <= 0 || m_SurfaceHeight <= 0) {
        return false;
    }

    int winW = 0, winH = 0;
    SDL_GetWindowSize(window, &winW, &winH);
    if (winW <= 0 || winH <= 0) {
        return false;
    }

    int originX = 0, originY = 0, drawW = 0, drawH = 0;
    getOverlayOrigin(window, originX, originY, drawW, drawH);

    float scaleX = static_cast<float>(drawW) / static_cast<float>(winW);
    float scaleY = static_cast<float>(drawH) / static_cast<float>(winH);

    int px = static_cast<int>(winX * scaleX);
    int py = static_cast<int>(winY * scaleY);

    outSurfX = px - originX;
    outSurfY = py - originY;
    return (outSurfX >= 0 && outSurfX < m_SurfaceWidth && outSurfY >= 0 && outSurfY < m_SurfaceHeight);
}

QuickMenu::ActionId QuickMenu::hitTest(int surfX, int surfY) const
{
    for (const ControlRect& ctrl : m_Controls) {
        if (surfX >= ctrl.rect.x && surfX <= ctrl.rect.x + ctrl.rect.w &&
            surfY >= ctrl.rect.y && surfY <= ctrl.rect.y + ctrl.rect.h) {
            return ctrl.id;
        }
    }
    return ActionNone;
}

bool QuickMenu::isPointOverWidget(int windowX, int windowY, SDL_Window* window) const
{
    int sx = 0, sy = 0;
    if (!mapWindowToSurface(windowX, windowY, window, sx, sy)) {
        return false;
    }

    if (m_Open) {
        return true;
    }
    if (m_ShowFloatingBall) {
        return hitTest(sx, sy) == ActionFloatingBall;
    }
    return false;
}

void QuickMenu::updateVolumeFromSurfaceX(int surfX)
{
    if (m_VolumeTrackRect.w <= 0 || Session::get() == nullptr) {
        return;
    }
    float ratio = static_cast<float>(surfX - m_VolumeTrackRect.x) / static_cast<float>(m_VolumeTrackRect.w);
    ratio = std::clamp(ratio, 0.0f, 1.0f);
    int newVol = static_cast<int>(std::round(ratio * 40.0f)) * 5; // 5% steps from 0% to 200%
    if (newVol != Session::get()->getAudioVolume()) {
        Session::get()->setAudioVolume(newVol);
        if (newVol > 0 && Session::get()->isUserAudioMuted()) {
            Session::get()->setUserAudioMuted(false);
        }
        renderPanel();
    }
}

void QuickMenu::loadPendingStreamSettings()
{
    StreamingPreferences* prefs = Session::get() ? Session::get()->getPreferences() : StreamingPreferences::get();
    if (prefs == nullptr) {
        return;
    }

    m_PendingWidth = prefs->width;
    m_PendingHeight = prefs->height;
    m_PendingFps = prefs->fps;
    m_PendingBitrateKbps = prefs->bitrateKbps;
    m_PendingHdr = prefs->enableHdr;
    m_PendingYuv444 = prefs->enableYUV444;
    m_StreamSettingsDirty = false;

    m_ResOptions.clear();
    const ResOption kStandardRes[] = {
        { 1280, 720 },
        { 1920, 1080 },
        { 2560, 1440 },
        { 2560, 1600 },
        { 3440, 1440 },
        { 3840, 2160 }
    };
    auto addUniqueRes = [&](int w, int h) {
        if (w <= 0 || h <= 0) return;
        for (const ResOption& r : m_ResOptions) {
            if (r.w == w && r.h == h) return;
        }
        m_ResOptions.append({ w, h });
    };

    for (const ResOption& r : kStandardRes) {
        addUniqueRes(r.w, r.h);
    }

    // Include desktop native resolution of display 0
    SDL_DisplayMode desktopMode;
    if (SDL_GetDesktopDisplayMode(0, &desktopMode) == 0) {
        addUniqueRes(desktopMode.w, desktopMode.h);
    }

    // Ensure current configured resolution is in the list
    addUniqueRes(m_PendingWidth, m_PendingHeight);

    std::sort(m_ResOptions.begin(), m_ResOptions.end(), [](const ResOption& a, const ResOption& b) {
        if (a.w * a.h != b.w * b.h) return a.w * a.h < b.w * b.h;
        return a.w < b.w;
    });
}

void QuickMenu::stepResolution(int delta)
{
    if (m_ResOptions.isEmpty()) {
        return;
    }

    int curIdx = 0;
    for (int i = 0; i < m_ResOptions.size(); i++) {
        if (m_ResOptions[i].w == m_PendingWidth && m_ResOptions[i].h == m_PendingHeight) {
            curIdx = i;
            break;
        }
    }

    int nextIdx = (curIdx + delta + m_ResOptions.size()) % m_ResOptions.size();
    m_PendingWidth = m_ResOptions[nextIdx].w;
    m_PendingHeight = m_ResOptions[nextIdx].h;

    StreamingPreferences* prefs = Session::get() ? Session::get()->getPreferences() : StreamingPreferences::get();
    if (prefs && prefs->autoAdjustBitrate) {
        m_PendingBitrateKbps = StreamingPreferences::getDefaultBitrate(m_PendingWidth, m_PendingHeight, m_PendingFps, m_PendingYuv444);
    }
    m_StreamSettingsDirty = true;
    renderPanel();
}

void QuickMenu::stepFps(int delta)
{
    static const int kFpsList[] = { 30, 60, 90, 120, 144, 165, 240 };
    constexpr int kCount = static_cast<int>(SDL_arraysize(kFpsList));

    int curIdx = 1; // default 60
    for (int i = 0; i < kCount; i++) {
        if (kFpsList[i] == m_PendingFps) {
            curIdx = i;
            break;
        }
        if (kFpsList[i] > m_PendingFps) {
            curIdx = i;
            break;
        }
    }

    int nextIdx = (curIdx + delta + kCount) % kCount;
    m_PendingFps = kFpsList[nextIdx];

    StreamingPreferences* prefs = Session::get() ? Session::get()->getPreferences() : StreamingPreferences::get();
    if (prefs && prefs->autoAdjustBitrate) {
        m_PendingBitrateKbps = StreamingPreferences::getDefaultBitrate(m_PendingWidth, m_PendingHeight, m_PendingFps, m_PendingYuv444);
    }
    m_StreamSettingsDirty = true;
    renderPanel();
}

void QuickMenu::stepBitrate(int delta)
{
    StreamingPreferences* prefs = Session::get() ? Session::get()->getPreferences() : StreamingPreferences::get();
    int maxKbps = (prefs && prefs->unlockBitrate) ? 500000 : 150000;
    int stepKbps = (m_PendingBitrateKbps < 20000) ? 2000 : ((m_PendingBitrateKbps < 100000) ? 10000 : 25000);
    if (delta < 0 && m_PendingBitrateKbps <= 20000) {
        stepKbps = 2000;
    }
    else if (delta < 0 && m_PendingBitrateKbps <= 100000) {
        stepKbps = 10000;
    }

    m_PendingBitrateKbps = std::clamp(m_PendingBitrateKbps + delta * stepKbps, 2000, maxKbps);
    if (Session::get() != nullptr) {
        // Apply live bitrate adjustment without disconnecting the stream
        Session::get()->setLiveBitrate(m_PendingBitrateKbps);
    }
    renderPanel();
}

void QuickMenu::applyStreamSettingsAndReconnect()
{
    StreamingPreferences* prefs = Session::get() ? Session::get()->getPreferences() : StreamingPreferences::get();
    if (prefs == nullptr || Session::get() == nullptr) {
        return;
    }

    prefs->width = m_PendingWidth;
    prefs->height = m_PendingHeight;
    prefs->fps = m_PendingFps;
    prefs->bitrateKbps = m_PendingBitrateKbps;
    prefs->enableHdr = m_PendingHdr;
    prefs->enableYUV444 = m_PendingYuv444;
    prefs->save();

    m_StreamSettingsDirty = false;
    close();
    Session::get()->requestReconnect();
}

void QuickMenu::executeAction(ActionId action)
{
    if (Session::get() == nullptr) {
        return;
    }

    switch (action) {
    case ActionFloatingBall:
        open();
        break;
    case ActionClose:
        close();
        break;
    case ActionToggleMute:
        Session::get()->setUserAudioMuted(!Session::get()->isUserAudioMuted());
        renderPanel();
        break;
    case ActionVolumeSlider:
        Session::get()->setAudioVolume(100);
        renderPanel();
        break;
    case ActionToggleStats:
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionToggleStats);
        renderPanel();
        break;
    case ActionToggleMouseMode:
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionToggleMouseMode);
        // Keep cursor visible while menu remains open
        if (SDL_GetRelativeMouseMode()) {
            m_InputHandler->setCaptureActive(false);
        }
        SDL_ShowCursor(SDL_ENABLE);
        renderPanel();
        break;
    case ActionToggleFullscreen:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionToggleFullscreen);
        break;
    case ActionToggleGrab:
        m_WasCaptureActiveBeforeOpen = !m_WasCaptureActiveBeforeOpen;
        if (!m_WasCaptureActiveBeforeOpen) {
            m_InputHandler->setCaptureActive(false);
        }
        renderPanel();
        break;
    case ActionSendWinD:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionSendWinD);
        break;
    case ActionSendAltTab:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionSendAltTab);
        break;
    case ActionPasteClipboard:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionPasteClipboard);
        break;
    case ActionDisconnect:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionDisconnect);
        break;
    case ActionQuitApp:
        close();
        m_InputHandler->triggerQuickAction(SdlInputHandler::QuickActionQuitApp);
        break;
    case ActionResPrev:
        stepResolution(-1);
        break;
    case ActionResNext:
        stepResolution(1);
        break;
    case ActionFpsPrev:
        stepFps(-1);
        break;
    case ActionFpsNext:
        stepFps(1);
        break;
    case ActionBitratePrev:
        stepBitrate(-1);
        break;
    case ActionBitrateNext:
        stepBitrate(1);
        break;
    case ActionToggleHdr:
        m_PendingHdr = !m_PendingHdr;
        m_StreamSettingsDirty = true;
        renderPanel();
        break;
    case ActionToggleYuv444:
        m_PendingYuv444 = !m_PendingYuv444;
        if (Session::get() && Session::get()->getPreferences() && Session::get()->getPreferences()->autoAdjustBitrate) {
            m_PendingBitrateKbps = StreamingPreferences::getDefaultBitrate(m_PendingWidth, m_PendingHeight, m_PendingFps, m_PendingYuv444);
        }
        m_StreamSettingsDirty = true;
        renderPanel();
        break;
    case ActionApplyReconnect:
        applyStreamSettingsAndReconnect();
        break;
    case ActionToggleLocalGestures:
        m_InputHandler->toggleLocalTouchpadGestures();
        renderPanel();
        break;
    default:
        break;
    }
}

bool QuickMenu::handleMouseMotion(const SDL_MouseMotionEvent* event, SDL_Window* window)
{
    // If relative mouse mode is active, user is playing FPS game; don't intercept
    if (!m_Open && !m_DraggingWidget && SDL_GetRelativeMouseMode()) {
        return false;
    }

    if (m_DraggingWidget && window != nullptr) {
        int winW = 0, winH = 0, drawW = 0, drawH = 0, ox = 0, oy = 0;
        SDL_GetWindowSize(window, &winW, &winH);
        getOverlayOrigin(window, ox, oy, drawW, drawH);
        float scaleX = (winW > 0) ? static_cast<float>(drawW) / static_cast<float>(winW) : 1.0f;
        float scaleY = (winH > 0) ? static_cast<float>(drawH) / static_cast<float>(winH) : 1.0f;

        int dxWin = event->x - m_DragStartWinX;
        int dyWin = event->y - m_DragStartWinY;
        if (std::abs(dxWin) > 4 || std::abs(dyWin) > 4) {
            m_DragMoved = true;
        }
        if (m_DragMoved) {
            m_HasCustomPos = true;
            m_PosX = m_DragStartPosX + static_cast<int>(dxWin * scaleX);
            m_PosY = m_DragStartPosY + static_cast<int>(dyWin * scaleY);
            clampCustomPosition(window);
            if (m_Open) {
                renderPanel();
            }
            else {
                renderFloatingBall();
            }
        }
        return true;
    }

    int sx = 0, sy = 0;
    bool inside = mapWindowToSurface(event->x, event->y, window, sx, sy);

    if (m_Open) {
        if (m_DraggingVolume) {
            updateVolumeFromSurfaceX(sx);
            return true;
        }
        ActionId nextHover = inside ? hitTest(sx, sy) : ActionNone;
        if (nextHover != m_HoveredAction) {
            m_HoveredAction = nextHover;
            renderPanel();
        }
        return true; // Consume all mouse motion while menu is open
    }

    if (m_ShowFloatingBall) {
        bool overBall = inside && (hitTest(sx, sy) == ActionFloatingBall);
        if (overBall != m_BallHovered) {
            m_BallHovered = overBall;
            renderFloatingBall();
        }
        return overBall;
    }

    return false;
}

bool QuickMenu::handleMouseButton(const SDL_MouseButtonEvent* event, SDL_Window* window)
{
    if (!m_Open && !m_DraggingWidget && SDL_GetRelativeMouseMode()) {
        return false;
    }

    int sx = 0, sy = 0;
    bool inside = mapWindowToSurface(event->x, event->y, window, sx, sy);

    if (m_Open) {
        if (event->button == SDL_BUTTON_LEFT) {
            if (event->state == SDL_PRESSED) {
                if (!inside) {
                    close();
                    return true;
                }
                ActionId hit = hitTest(sx, sy);
                if (hit == ActionVolumeSlider) {
                    m_DraggingVolume = true;
                    updateVolumeFromSurfaceX(sx);
                }
                else if (hit == ActionDragHeader) {
                    int ox = 0, oy = 0, dw = 0, dh = 0;
                    getOverlayOrigin(window, ox, oy, dw, dh);
                    m_DraggingWidget = true;
                    m_DragMoved = false;
                    m_DragStartWinX = event->x;
                    m_DragStartWinY = event->y;
                    m_DragStartPosX = ox;
                    m_DragStartPosY = oy;
                }
                else if (hit != ActionNone) {
                    executeAction(hit);
                }
            }
            else if (event->state == SDL_RELEASED) {
                m_DraggingVolume = false;
                m_DraggingWidget = false;
                m_DragMoved = false;
            }
        }
        else if (event->button == SDL_BUTTON_RIGHT && event->state == SDL_PRESSED) {
            close();
        }
        return true; // Consume all clicks while menu is open
    }

    if (m_ShowFloatingBall && event->button == SDL_BUTTON_LEFT) {
        if (event->state == SDL_PRESSED && inside && hitTest(sx, sy) == ActionFloatingBall) {
            int ox = 0, oy = 0, dw = 0, dh = 0;
            getOverlayOrigin(window, ox, oy, dw, dh);
            m_DraggingWidget = true;
            m_DragMoved = false;
            m_DragStartWinX = event->x;
            m_DragStartWinY = event->y;
            m_DragStartPosX = ox;
            m_DragStartPosY = oy;
            return true;
        }
        else if (event->state == SDL_RELEASED && m_DraggingWidget) {
            bool wasDragged = m_DragMoved;
            m_DraggingWidget = false;
            m_DragMoved = false;
            if (!wasDragged) {
                open();
            }
            return true;
        }
    }

    return false;
}

bool QuickMenu::handleKeyEvent(const SDL_KeyboardEvent* event)
{
    if (!m_Open) {
        return false;
    }

    if (event->state == SDL_PRESSED) {
        constexpr int kCount = static_cast<int>(SDL_arraysize(kNavigableActions));
        switch (event->keysym.sym) {
        case SDLK_ESCAPE:
            close();
            break;
        case SDLK_UP:
            m_SelectedIndex = (m_SelectedIndex - 1 + kCount) % kCount;
            renderPanel();
            break;
        case SDLK_DOWN:
            m_SelectedIndex = (m_SelectedIndex + 1) % kCount;
            renderPanel();
            break;
        case SDLK_LEFT:
            if (kNavigableActions[m_SelectedIndex] == ActionVolumeSlider && Session::get()) {
                Session::get()->setAudioVolume(Session::get()->getAudioVolume() - 10);
                renderPanel();
            }
            break;
        case SDLK_RIGHT:
            if (kNavigableActions[m_SelectedIndex] == ActionVolumeSlider && Session::get()) {
                Session::get()->setAudioVolume(Session::get()->getAudioVolume() + 10);
                renderPanel();
            }
            break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE:
            executeAction(kNavigableActions[m_SelectedIndex]);
            break;
        default:
            break;
        }
    }

    return true;
}

bool QuickMenu::handleControllerButton(const SDL_ControllerButtonEvent* event)
{
    if (!m_Open) {
        return false;
    }

    if (event->state == SDL_PRESSED) {
        constexpr int kCount = static_cast<int>(SDL_arraysize(kNavigableActions));
        switch (event->button) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP:
            m_SelectedIndex = (m_SelectedIndex - 1 + kCount) % kCount;
            renderPanel();
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            m_SelectedIndex = (m_SelectedIndex + 1) % kCount;
            renderPanel();
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            if (kNavigableActions[m_SelectedIndex] == ActionVolumeSlider && Session::get()) {
                Session::get()->setAudioVolume(Session::get()->getAudioVolume() - 10);
                renderPanel();
            }
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            if (kNavigableActions[m_SelectedIndex] == ActionVolumeSlider && Session::get()) {
                Session::get()->setAudioVolume(Session::get()->getAudioVolume() + 10);
                renderPanel();
            }
            break;
        case SDL_CONTROLLER_BUTTON_A:
            executeAction(kNavigableActions[m_SelectedIndex]);
            break;
        case SDL_CONTROLLER_BUTTON_B:
            close();
            break;
        default:
            break;
        }
    }

    return true;
}
