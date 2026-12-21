#include "ghostrider_launcher_ui.h"

#include "ghostrider_achievements.h"
#include "ghostrider_cheats.h"
#include "ps2_runtime.h"
#include "raylib.h"
#include "rlgl.h"
#include "Stubs/Pad.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

namespace ghostrider
{
    namespace
    {
        const Color kOverlay{8, 9, 14, 232};
        const Color kPanel{21, 23, 31, 255};
        const Color kPanel2{29, 32, 43, 255};
        const Color kSidebar{15, 17, 24, 255};
        const Color kBorder{50, 55, 70, 255};
        const Color kText{238, 240, 246, 255};
        const Color kMuted{156, 164, 184, 255};
        const Color kDim{108, 116, 136, 255};
        const Color kAccent{255, 106, 26, 255};
        const Color kAccentSoft{255, 158, 66, 255};
        const Color kGreen{92, 214, 140, 255};
        const Color kYellow{255, 204, 92, 255};
        const Color kRed{232, 88, 88, 255};
        const Color kBadgeBlue{96, 160, 255, 255};

        const char *const kTabNames[8] = {
            "Play", "Video", "Controls", "Cheats", "Mods", "Upscalers", "Achievements", "About"};

        struct AchievementDef
        {
            const char *event;
            const char *title;
            const char *desc;
        };

        const AchievementDef kAchievements[10] = {
            {"first_ride", "First Ride", "Enter gameplay with a valid health value."},
            {"hells_edge", "Hell's Edge", "Survive at 15% health or less."},
            {"spirit_full", "Spirit Full", "Fill the Spirit gauge to 100%."},
            {"link_full", "Full Link", "Fill the Link Charge gauge to 100%."},
            {"cheat_master", "Cheat Master", "Unlock the cheats in the Cheats menu."},
            {"comics_complete", "Cover Collector", "Unlock every comic cover."},
            {"movies_complete", "Midnight Movies", "Unlock every movie."},
            {"gallery_complete", "Gallery Master", "Unlock every gallery entry."},
            {"specials_max", "Specialist", "Max out all five specials."},
            {"moves_max", "Move Master", "Max out all three move categories."},
        };

        std::string formatPathShort(const std::filesystem::path &path)
        {
            return path.empty() ? std::string("(not set)") : path.generic_string();
        }

        std::string formatDuration(int totalSeconds)
        {
            const int h = totalSeconds / 3600;
            const int m = (totalSeconds / 60) % 60;
            const int s = totalSeconds % 60;
            char buf[32]{};
            std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", h, m, s);
            return buf;
        }

        struct UiImpl
        {
            Font font{};
            Font bold{};
            bool fontsLoaded = false;
            double openedAt = 0.0;
            bool padOverrideApplied = false;
        };

        std::unique_ptr<UiImpl> g_impl;

        constexpr float kCanvasW = 1280.0f;
        constexpr float kCanvasH = 720.0f;

        class LauncherUi
        {
        public:
            explicit LauncherUi(LauncherUiState &state)
                : st(state), s(*state.settings)
            {
                scale = std::min(GetScreenWidth() / kCanvasW, GetScreenHeight() / kCanvasH);
                if (scale <= 0.0f)
                    scale = 1.0f;
                ox = (GetScreenWidth() - kCanvasW * scale) * 0.5f;
                oy = (GetScreenHeight() - kCanvasH * scale) * 0.5f;
                const Vector2 mouse = GetMousePosition();
                mx = (mouse.x - ox) / scale;
                my = (mouse.y - oy) / scale;
                mouseMoved = std::fabs(GetMouseDelta().x) + std::fabs(GetMouseDelta().y) > 0.5f;
                mouseClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
                mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
                font = g_impl && g_impl->fontsLoaded ? g_impl->font : GetFontDefault();
                bold = g_impl && g_impl->fontsLoaded ? g_impl->bold : GetFontDefault();
                tab = std::clamp(s.lastTab, 0, 7);
            }

            void draw();

        private:
            LauncherUiState &st;
            Settings &s;
            Font font{};
            Font bold{};
            int tab = 0;
            float scale = 1.0f;
            float ox = 0.0f;
            float oy = 0.0f;
            float mx = 0.0f;
            float my = 0.0f;
            bool mouseMoved = false;
            bool mouseClicked = false;
            bool mouseDown = false;
            int focus = 0;
            int focusCount = 0;
            bool mouseActive = false;
            bool navUp = false;
            bool navDown = false;
            bool navLeft = false;
            bool navRight = false;
            bool navActivate = false;
            bool navBack = false;
            bool tabPrev = false;
            bool tabNext = false;
            int gamepad = -1;

            float X(float x) const { return ox + x * scale; }
            float Y(float y) const { return oy + y * scale; }
            float S(float v) const { return v * scale; }
            Rectangle R(float x, float y, float w, float h) const { return Rectangle{X(x), Y(y), S(w), S(h)}; }

            bool hover(float x, float y, float w, float h) const
            {
                return mx >= x && mx <= x + w && my >= y && my <= y + h;
            }

            Vector2 measure(const char *text, float size, bool useBold) const
            {
                const Font f = useBold ? bold : font;
                return MeasureTextEx(f, text, S(size), useBold ? S(1.0f) : S(0.6f));
            }

            void text(const char *value, float x, float y, float size, Color color, bool useBold = false) const
            {
                const Font f = useBold ? bold : font;
                DrawTextEx(f, value, Vector2{X(x), Y(y)}, S(size), useBold ? S(1.0f) : S(0.6f), color);
            }

            void textRight(const char *value, float xRight, float y, float size, Color color, bool useBold = false) const
            {
                const Vector2 m = measure(value, size, useBold);
                text(value, xRight - m.x / scale, y, size, color, useBold);
            }

            void textCentered(const char *value, float x, float y, float w, float size, Color color, bool useBold = false) const
            {
                const Vector2 m = measure(value, size, useBold);
                text(value, x + (w - m.x / scale) * 0.5f, y, size, color, useBold);
            }

            void textClipped(const char *value, float x, float y, float size, Color color, float maxWidth, bool useBold = false) const
            {
                std::string str = value ? value : "";
                if (measure(str.c_str(), size, useBold).x / scale <= maxWidth)
                {
                    text(str.c_str(), x, y, size, color, useBold);
                    return;
                }
                const char *ellipsis = "...";
                while (str.size() > 3)
                {
                    str.pop_back();
                    const std::string candidate = str + ellipsis;
                    if (measure(candidate.c_str(), size, useBold).x / scale <= maxWidth)
                    {
                        text(candidate.c_str(), x, y, size, color, useBold);
                        return;
                    }
                }
                text(ellipsis, x, y, size, color, useBold);
            }

            float wrappedHeight(const std::string &value, float maxWidth, float size, float lineHeight) const
            {
                float y = 0.0f;
                std::string line;
                size_t i = 0;
                while (i <= value.size())
                {
                    if (i == value.size() || value[i] == '\n')
                    {
                        y += lineHeight;
                        line.clear();
                        ++i;
                        continue;
                    }
                    const size_t wordStart = i;
                    while (i < value.size() && value[i] != ' ' && value[i] != '\n')
                        ++i;
                    const std::string word = value.substr(wordStart, i - wordStart);
                    const std::string candidate = line.empty() ? word : line + " " + word;
                    if (!line.empty() && measure(candidate.c_str(), size, false).x / scale > maxWidth)
                    {
                        y += lineHeight;
                        line = word;
                    }
                    else
                    {
                        line = candidate;
                    }
                    if (i < value.size() && value[i] == ' ')
                        ++i;
                }
                return y;
            }

            void wrapped(const std::string &value, float x, float y, float maxWidth, float size, Color color, float lineHeight, int maxLines = 99) const
            {
                std::string line;
                int lines = 0;
                float cy = y;
                auto flush = [&]() -> bool
                {
                    if (line.empty())
                        return true;
                    if (lines >= maxLines)
                        return false;
                    textClipped(line.c_str(), x, cy, size, color, maxWidth);
                    cy += lineHeight;
                    ++lines;
                    line.clear();
                    return true;
                };
                size_t i = 0;
                while (i <= value.size())
                {
                    if (i == value.size() || value[i] == '\n')
                    {
                        if (!flush())
                            break;
                        ++i;
                        continue;
                    }
                    const size_t wordStart = i;
                    while (i < value.size() && value[i] != ' ' && value[i] != '\n')
                        ++i;
                    const std::string word = value.substr(wordStart, i - wordStart);
                    const std::string candidate = line.empty() ? word : line + " " + word;
                    if (!line.empty() && measure(candidate.c_str(), size, false).x / scale > maxWidth)
                    {
                        if (!flush())
                            break;
                        line = word;
                    }
                    else
                    {
                        line = candidate;
                    }
                    if (i < value.size() && value[i] == ' ')
                        ++i;
                }
                if (lines < maxLines && !line.empty())
                    flush();
            }

            void card(float x, float y, float w, float h, Color fill = kPanel2, Color border = kBorder) const
            {
                const Rectangle r = R(x, y, w, h);
                DrawRectangleRounded(r, 0.12f, 8, fill);
                DrawRectangleRoundedLinesEx(r, 0.12f, 8, std::max(1.0f, S(1.0f)), border);
            }

            bool registerWidget(float x, float y, float w, float h, Rectangle &outRect, Color &outBg, Color &outBorder)
            {
                const int idx = focusCount++;
                const bool isHover = hover(x, y, w, h);
                if (isHover && mouseMoved)
                {
                    focus = idx;
                    mouseActive = true;
                }
                if (isHover && mouseClicked)
                {
                    focus = idx;
                    mouseActive = true;
                }
                const bool focused = idx == focus;
                outRect = R(x, y, w, h);
                if (focused)
                {
                    outBg = Color{41, 45, 62, 255};
                    outBorder = kAccent;
                }
                else if (isHover)
                {
                    outBg = Color{35, 38, 51, 255};
                    outBorder = Color{78, 85, 106, 255};
                }
                else
                {
                    outBg = kPanel2;
                    outBorder = Color{46, 50, 64, 255};
                }
                DrawRectangleRounded(outRect, 0.20f, 8, outBg);
                DrawRectangleRoundedLinesEx(outRect, 0.20f, 8, focused ? std::max(1.5f, S(2.0f)) : std::max(1.0f, S(1.0f)), outBorder);
                return focused;
            }

            bool checkbox(float x, float y, float w, float h, const char *label, const char *sub, bool &value, bool &changed)
            {
                Rectangle rr{};
                Color bg{}, border{};
                const bool focused = registerWidget(x, y, w, h, rr, bg, border);
                const bool isHover = hover(x, y, w, h);
                bool toggle = focused && navActivate;
                if (isHover && mouseClicked)
                {
                    toggle = true;
                    focus = focusCount - 1;
                }
                if (toggle)
                {
                    value = !value;
                    changed = true;
                }

                const float badgeW = 70.0f;
                const float badgeH = 27.0f;
                const float bx = x + w - badgeW - 14.0f;
                const float by = y + (h - badgeH) * 0.5f;
                const Rectangle badge = R(bx, by, badgeW, badgeH);
                DrawRectangleRounded(badge, 0.5f, 8, value ? Color{52, 96, 66, 255} : Color{44, 48, 62, 255});
                DrawRectangleRoundedLinesEx(badge, 0.5f, 8, std::max(1.0f, S(1.0f)), value ? kGreen : Color{72, 78, 96, 255});
                textCentered(value ? "ON" : "OFF", bx, by + 5.0f, badgeW, 14.0f, value ? kGreen : kMuted, true);

                const float textMaxW = w - 30.0f - badgeW - 14.0f;
                if (sub && sub[0] != '\0' && h >= 50.0f)
                {
                    textClipped(label, x + 16.0f, y + 8.0f, 16.0f, focused ? kText : kText, textMaxW, true);
                    textClipped(sub, x + 16.0f, y + 28.0f, 12.0f, kMuted, textMaxW);
                }
                else
                {
                    textClipped(label, x + 16.0f, y + (h - 19.0f) * 0.5f, 16.0f, kText, textMaxW, true);
                }
                return changed;
            }

            bool selector(float x, float y, float w, float h, const char *label, const std::vector<std::string> &options, int &value, bool &changed)
            {
                Rectangle rr{};
                Color bg{}, border{};
                const bool focused = registerWidget(x, y, w, h, rr, bg, border);
                const bool isHover = hover(x, y, w, h);
                const int count = static_cast<int>(options.size());
                if (count <= 0)
                    return false;
                value = std::clamp(value, 0, count - 1);
                const float labelW = w * 0.47f;
                textClipped(label, x + 16.0f, y + (h - 19.0f) * 0.5f, 16.0f, kText, labelW - 24.0f, true);

                const float ctrlX = x + labelW;
                const float ctrlW = w - labelW - 12.0f;
                const float arrowW = 32.0f;
                const Rectangle leftArrow = R(ctrlX, y + 5.0f, arrowW, h - 10.0f);
                const Rectangle rightArrow = R(ctrlX + ctrlW - arrowW, y + 5.0f, arrowW, h - 10.0f);
                const bool leftHover = mx >= ctrlX && mx <= ctrlX + arrowW && my >= y && my <= y + h;
                const bool rightHover = mx >= ctrlX + ctrlW - arrowW && mx <= ctrlX + ctrlW && my >= y && my <= y + h;
                DrawRectangleRounded(leftArrow, 0.35f, 6, leftHover ? Color{58, 64, 84, 255} : Color{42, 46, 61, 255});
                DrawRectangleRounded(rightArrow, 0.35f, 6, rightHover ? Color{58, 64, 84, 255} : Color{42, 46, 61, 255});
                textCentered("<", ctrlX, y + (h - 24.0f) * 0.5f, arrowW, 22.0f, focused ? kAccent : kMuted, true);
                textCentered(">", ctrlX + ctrlW - arrowW, y + (h - 24.0f) * 0.5f, arrowW, 22.0f, focused ? kAccent : kMuted, true);
                textCentered(options[value].c_str(), ctrlX + arrowW, y + (h - 18.0f) * 0.5f, ctrlW - arrowW * 2.0f, 15.0f, kText, false);

                int delta = 0;
                if (isHover && mouseClicked)
                {
                    focus = focusCount - 1;
                    if (mx < ctrlX + ctrlW * 0.5f)
                        delta = -1;
                    else
                        delta = 1;
                }
                if (focused && navLeft)
                    delta = -1;
                if (focused && navRight)
                    delta = 1;
                if (delta != 0)
                {
                    const int next = (value + delta + count) % count;
                    if (next != value)
                    {
                        value = next;
                        changed = true;
                    }
                }
                return changed;
            }

            bool button(float x, float y, float w, float h, const char *label, bool primary, bool enabled = true)
            {
                Rectangle rr{};
                Color bg{};
                Color border{};
                const int idx = focusCount;
                const bool focused = registerWidget(x, y, w, h, rr, bg, border);
                // Paint over the generic row background for the button look.
                const bool isHover = hover(x, y, w, h);
                if (!enabled)
                {
                    bg = Color{36, 38, 48, 255};
                    border = Color{54, 58, 72, 255};
                }
                else if (primary)
                {
                    bg = focused ? Color{255, 128, 48, 255} : Color{232, 96, 28, 255};
                    border = focused ? Color{255, 214, 160, 255} : Color{255, 146, 60, 255};
                }
                else
                {
                    bg = focused ? Color{52, 57, 76, 255} : (isHover ? Color{42, 46, 62, 255} : Color{34, 37, 50, 255});
                    border = focused ? kAccent : Color{70, 76, 96, 255};
                }
                DrawRectangleRounded(rr, 0.30f, 8, bg);
                DrawRectangleRoundedLinesEx(rr, 0.30f, 8, focused ? std::max(1.5f, S(2.0f)) : std::max(1.0f, S(1.0f)), border);
                textCentered(label, x, y + (h - 20.0f) * 0.5f, w, 17.0f, !enabled ? kDim : (primary ? Color{20, 14, 10, 255} : kText), true);
                (void)idx;
                if (!enabled)
                    return false;
                if (focused && navActivate)
                    return true;
                if (isHover && mouseClicked)
                    return true;
                return false;
            }

            bool intSlider(float x, float y, float w, float h, const char *label, int &value, int minV, int maxV, int step, const char *suffix, bool &changed)
            {
                Rectangle rr{};
                Color bg{}, border{};
                const bool focused = registerWidget(x, y, w, h, rr, bg, border);
                const bool isHover = hover(x, y, w, h);
                const float labelW = w * 0.40f;
                const float trackX = x + labelW;
                const float trackW = w - labelW - 92.0f;
                const float trackY = y + h * 0.5f - 4.0f;
                const float trackH = 8.0f;
                textClipped(label, x + 16.0f, y + (h - 19.0f) * 0.5f, 16.0f, kText, labelW - 24.0f, true);

                if (isHover && (mouseClicked || mouseDown) && mx >= trackX && mx <= trackX + trackW)
                {
                    focus = focusCount - 1;
                    const float t = std::clamp((mx - trackX) / trackW, 0.0f, 1.0f);
                    const int next = std::clamp(static_cast<int>(std::lround(minV + t * (maxV - minV))), minV, maxV);
                    if (next != value)
                    {
                        value = next;
                        changed = true;
                    }
                }
                if (focused && navLeft)
                {
                    const int next = std::clamp(value - step, minV, maxV);
                    if (next != value)
                    {
                        value = next;
                        changed = true;
                    }
                }
                if (focused && navRight)
                {
                    const int next = std::clamp(value + step, minV, maxV);
                    if (next != value)
                    {
                        value = next;
                        changed = true;
                    }
                }

                DrawRectangleRounded(R(trackX, trackY, trackW, trackH), 0.8f, 6, Color{48, 53, 69, 255});
                const float t = maxV > minV ? static_cast<float>(value - minV) / static_cast<float>(maxV - minV) : 0.0f;
                DrawRectangleRounded(R(trackX, trackY, std::max(4.0f, trackW * t), trackH), 0.8f, 6, focused ? kAccentSoft : kAccent);
                const float knobX = trackX + trackW * t;
                DrawCircle(static_cast<int>(X(knobX)), static_cast<int>(Y(y + h * 0.5f)), S(9.0f), Color{245, 247, 252, 255});
                DrawCircle(static_cast<int>(X(knobX)), static_cast<int>(Y(y + h * 0.5f)), S(5.0f), kAccent);

                char val[32]{};
                std::snprintf(val, sizeof(val), "%d%s", value, suffix ? suffix : "");
                textRight(val, x + w - 14.0f, y + (h - 18.0f) * 0.5f, 15.0f, focused ? kAccentSoft : kText, true);
                return changed;
            }

            bool floatSlider(float x, float y, float w, float h, const char *label, float &value, float minV, float maxV, float step, bool enabled, bool &changed)
            {
                Rectangle rr{};
                Color bg{}, border{};
                const bool focused = registerWidget(x, y, w, h, rr, bg, border) && enabled;
                const bool isHover = hover(x, y, w, h) && enabled;
                const float labelW = w * 0.40f;
                const float trackX = x + labelW;
                const float trackW = w - labelW - 92.0f;
                const float trackY = y + h * 0.5f - 4.0f;
                const float trackH = 8.0f;
                textClipped(label, x + 16.0f, y + (h - 19.0f) * 0.5f, 16.0f, enabled ? kText : kDim, labelW - 24.0f, true);

                if (enabled && isHover && (mouseClicked || mouseDown) && mx >= trackX && mx <= trackX + trackW)
                {
                    focus = focusCount - 1;
                    const float t = std::clamp((mx - trackX) / trackW, 0.0f, 1.0f);
                    const float next = std::clamp(minV + t * (maxV - minV), minV, maxV);
                    if (std::fabs(next - value) > 0.0001f)
                    {
                        value = next;
                        changed = true;
                    }
                }
                if (enabled && focused && navLeft)
                {
                    value = std::clamp(value - step, minV, maxV);
                    changed = true;
                }
                if (enabled && focused && navRight)
                {
                    value = std::clamp(value + step, minV, maxV);
                    changed = true;
                }

                DrawRectangleRounded(R(trackX, trackY, trackW, trackH), 0.8f, 6, Color{48, 53, 69, 255});
                const float t = maxV > minV ? std::clamp((value - minV) / (maxV - minV), 0.0f, 1.0f) : 0.0f;
                DrawRectangleRounded(R(trackX, trackY, std::max(4.0f, trackW * t), trackH), 0.8f, 6, enabled ? (focused ? kAccentSoft : kAccent) : Color{92, 98, 116, 255});
                const float knobX = trackX + trackW * t;
                DrawCircle(static_cast<int>(X(knobX)), static_cast<int>(Y(y + h * 0.5f)), S(9.0f), enabled ? Color{245, 247, 252, 255} : Color{140, 146, 162, 255});
                DrawCircle(static_cast<int>(X(knobX)), static_cast<int>(Y(y + h * 0.5f)), S(5.0f), enabled ? kAccent : Color{92, 98, 116, 255});

                char val[32]{};
                std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(std::lround(value * 100.0f)));
                textRight(val, x + w - 14.0f, y + (h - 18.0f) * 0.5f, 15.0f, enabled ? kText : kDim, true);
                return enabled && changed;
            }

            void applyVideo()
            {
                PS2Runtime::VideoOptions vo;
                vo.width = s.width;
                vo.height = s.height;
                vo.fullscreen = s.fullscreen;
                vo.vsync = s.vsync;
                vo.fpsLimit = s.fpsLimit;
                vo.aspectMode = s.aspectMode;
                vo.scaler = s.scaler;
                vo.sharpness = s.sharpness;
                st.runtime->applyVideoOptions(vo);
            }

            void applyPad()
            {
                PSPadConfig cfg;
                cfg.layout = s.padLayout;
                cfg.deadzonePercent = s.padDeadzone;
                cfg.sensitivityPercent = s.padSensitivity;
                cfg.invertY = s.padInvertY;
                st.runtime->padBackend().configure(cfg);
            }

            void save()
            {
                if (st.saveNow)
                    st.saveNow();
            }

            void drawSidebar();
            void drawHeader();
            void drawPlayTab(float cx, float cy, float cw, float ch);
            void drawVideoTab(float cx, float cy, float cw, float ch, int iy);
            void drawControlsTab(float cx, float cy, float cw, float ch, int iy);
            void drawCheatsTab(float cx, float cy, float cw, float ch, int iy);
            void drawModsTab(float cx, float cy, float cw, float ch);
            void drawUpscalersTab(float cx, float cy, float cw, float ch, int iy);
            void drawAchievementsTab(float cx, float cy, float cw, float ch);
            void drawAboutTab(float cx, float cy, float cw, float ch);
        };

        void LauncherUi::drawHeader()
        {
            DrawRectangle(S(0), S(0), S(kCanvasW), S(74), Color{13, 15, 21, 255});
            DrawRectangle(S(0), S(73), S(kCanvasW), S(1), Color{56, 42, 32, 255});
            DrawRectangle(S(28), S(20), S(5), S(34), kAccent);
            text("GHOST RIDER", 44.0f, 14.0f, 30.0f, kAccent, true);
            text("RECOMP LAUNCHER", 46.0f, 47.0f, 12.0f, kMuted, true);
            textRight("v0.1.0  |  PC recomp  |  60 fps / 4K / 16:9", 1252.0f, 30.0f, 14.0f, kMuted);
        }

        void LauncherUi::drawSidebar()
        {
            const float sx = 28.0f;
            const float sy = 92.0f;
            const float sw = 210.0f;
            const float sh = 598.0f;
            card(sx, sy, sw, sh, kSidebar, kBorder);
            for (int i = 0; i < 8; ++i)
            {
                const float bx = sx + 12.0f;
                const float by = sy + 14.0f + i * 54.0f;
                const float bw = sw - 24.0f;
                const float bh = 44.0f;
                const bool selected = i == tab;
                const bool isHover = hover(bx, by, bw, bh);
                if (isHover && mouseClicked)
                {
                    if (tab != i)
                    {
                        tab = i;
                        focus = 0;
                        focusCount = 0;
                        mouseActive = true;
                    }
                    s.lastTab = tab;
                }
                Color fill = Color{0, 0, 0, 0};
                if (selected)
                    fill = kAccent;
                else if (isHover)
                    fill = Color{34, 37, 50, 255};
                if (fill.a > 0)
                    DrawRectangleRounded(R(bx, by, bw, bh), 0.25f, 8, fill);
                if (selected)
                    DrawRectangle(S(bx), S(by + 10.0f), S(4), S(bh - 20.0f), Color{255, 225, 190, 255});
                text(kTabNames[i], bx + 20.0f, by + 12.0f, 16.0f, selected ? Color{20, 12, 8, 255} : kText, selected);
            }
            const int cheatCount = s.hasCheatEnabled() ? 1 : 0;
            (void)cheatCount;
            text("F1 / ESC  menu", sx + 18.0f, sy + sh - 62.0f, 12.0f, kDim);
            text("F11 fullscreen (in game)", sx + 18.0f, sy + sh - 44.0f, 12.0f, kDim);
            text("F12 screenshot (in game)", sx + 18.0f, sy + sh - 26.0f, 12.0f, kDim);
        }

        void LauncherUi::drawPlayTab(float cx, float cy, float cw, float ch)
        {
            (void)ch;
            text("Play", cx, cy, 28.0f, kText, true);
            text("Resume the game or check the current setup. Emulation is paused while this menu is open.", cx, cy + 36.0f, 14.0f, kMuted);

            const float top = cy + 68.0f;
            struct Row
            {
                const char *label;
                std::string value;
                Color color;
            };
            std::vector<Row> rows;
            rows.push_back({"Game data", formatPathShort(st.gameDir), kText});
            rows.push_back({"Settings file", formatPathShort(st.settingsPath), kText});
            rows.push_back({"GPU", st.upscalers.gpuName + " (" + st.upscalers.gpuVendor + ")", kText});
            std::string padText = "Keyboard (no gamepad detected)";
            if (gamepad >= 0)
            {
                const char *name = GetGamepadName(gamepad);
                padText = "Gamepad " + std::to_string(gamepad) + ": " + (name && name[0] ? name : "Unknown controller");
            }
            rows.push_back({"Controller", padText, gamepad >= 0 ? kGreen : kYellow});
            rows.push_back({"Achievements", achievementsConnected() ? "Connected to RecompLauncher (online sync)" : "Offline (launch from RecompLauncher to sync)", achievementsConnected() ? kGreen : kMuted});
            int activeCheats = 0;
            activeCheats += s.cheatInfiniteHealth ? 1 : 0;
            activeCheats += s.cheatInfiniteSpirit ? 1 : 0;
            activeCheats += s.cheatMaxLinkCharge ? 1 : 0;
            activeCheats += s.cheatInfiniteSouls ? 1 : 0;
            activeCheats += s.cheatExtraSouls ? 1 : 0;
            activeCheats += s.cheatQuickMaxSouls ? 1 : 0;
            activeCheats += s.cheatUnlockAllCheats ? 1 : 0;
            activeCheats += s.cheatUnlockComics ? 1 : 0;
            activeCheats += s.cheatUnlockMovies ? 1 : 0;
            activeCheats += s.cheatUnlockGallery ? 1 : 0;
            activeCheats += s.cheatMaxSpecials ? 1 : 0;
            activeCheats += s.cheatMaxMoves ? 1 : 0;
            rows.push_back({"Cheats", activeCheats > 0 ? (std::to_string(activeCheats) + " active (achievements become casual)") : "None active", activeCheats > 0 ? kYellow : kMuted});
            int enabledMods = 0;
            if (st.mods)
            {
                for (const auto &mod : *st.mods)
                    enabledMods += mod.enabled ? 1 : 0;
            }
            rows.push_back({"Mods", st.mods ? (std::to_string(enabledMods) + " of " + std::to_string(st.mods->size()) + " enabled") : "0 enabled", enabledMods > 0 ? kGreen : kMuted});

            for (size_t i = 0; i < rows.size(); ++i)
            {
                const float y = top + static_cast<float>(i) * 33.0f;
                card(cx, y, cw, 27.0f, Color{25, 28, 38, 235}, Color{40, 44, 57, 255});
                text(rows[i].label, cx + 14.0f, y + 5.0f, 13.0f, kMuted, true);
                textClipped(rows[i].value.c_str(), cx + 170.0f, y + 5.0f, 13.0f, rows[i].color, cw - 184.0f);
            }

            const float by = top + 8.0f * 33.0f + 22.0f;
            navUp = navUp || false;
            // Buttons are registered as widgets so D-pad navigation reaches them.
            const int savedFocus = focus;
            (void)savedFocus;
            bool dummyChanged = false;
            (void)dummyChanged;
            // Draw with a local focus range: Resume is index 0, Save & Close index 1.
            focusCount = 0;
            if (st.menuOpen && g_impl)
            {
                // Opening the menu sets focus to the first item (Resume).
            }
            if (button(cx, by, 280.0f, 52.0f, "Resume Game", true))
            {
                st.menuOpen = false;
            }
            if (button(cx + 298.0f, by, 250.0f, 52.0f, "Save Settings & Close", false))
            {
                save();
                st.menuOpen = false;
            }

            const float hy = by + 78.0f;
            card(cx, hy, cw, 150.0f, Color{22, 25, 34, 255}, kBorder);
            text("CONTROLS", cx + 18.0f, hy + 14.0f, 13.0f, kAccent, true);
            const char *lines[4] = {
                "F1 or ESC: open / close this launcher        F11 / F12: fullscreen and screenshots while playing",
                "Keyboard: arrows / W A S D move, Enter activates, Left / Right changes options, Q / E switch tabs",
                "Gamepad: D-pad moves, bottom face button confirms, right face button closes, LB / RB switch tabs",
                "Game controls: left stick / D-pad move, Cross attack, Circle jump, Square grapple, Triangle interaction",
            };
            for (int i = 0; i < 4; ++i)
                textClipped(lines[i], cx + 18.0f, hy + 42.0f + i * 24.0f, 13.0f, kMuted, cw - 36.0f);
        }

        void LauncherUi::drawVideoTab(float cx, float cy, float cw, float ch, int iy)
        {
            (void)ch;
            text("Video", cx, cy, 28.0f, kText, true);
            text("Output resolution, 16:9 framing, frame limit and OpenGL spatial scaling. Changes apply immediately.", cx, cy + 36.0f, 14.0f, kMuted);

            const int presetW[5] = {1280, 1600, 1920, 2560, 3840};
            const int presetH[5] = {720, 900, 1080, 1440, 2160};
            std::vector<std::string> resOptions = {
                "1280 x 720 (HD)", "1600 x 900", "1920 x 1080 (Full HD)",
                "2560 x 1440 (QHD)", "3840 x 2160 (4K UHD)"};
            int resIndex = -1;
            for (int i = 0; i < 5; ++i)
            {
                if (s.width == presetW[i] && s.height == presetH[i])
                    resIndex = i;
            }
            const bool customRes = resIndex < 0;
            if (customRes)
            {
                resOptions.push_back("Custom " + std::to_string(s.width) + " x " + std::to_string(s.height));
                resIndex = 5;
            }
            bool changed = false;
            if (selector(cx, iy, cw, 44.0f, "Window resolution", resOptions, resIndex, changed))
            {
                if (!customRes || resIndex < 5)
                {
                    s.width = presetW[resIndex];
                    s.height = presetH[resIndex];
                }
            }
            if (changed)
            {
                s.fullscreen = s.fullscreen; // keep; windowed resolution applies when not fullscreen
                applyVideo();
                save();
            }

            bool fsChanged = false;
            const float halfW = (cw - 16.0f) * 0.5f;
            checkbox(cx, iy + 52.0f, halfW, 44.0f, "Fullscreen", nullptr, s.fullscreen, fsChanged);
            bool vsChanged = false;
            checkbox(cx + halfW + 16.0f, iy + 52.0f, halfW, 44.0f, "VSync", nullptr, s.vsync, vsChanged);
            if (fsChanged || vsChanged)
            {
                applyVideo();
                save();
            }

            const std::vector<std::string> fpsOptions = {"30 fps", "60 fps", "120 fps", "144 fps"};
            const int fpsValues[4] = {30, 60, 120, 144};
            int fpsIndex = 1;
            for (int i = 0; i < 4; ++i)
            {
                if (fpsValues[i] == s.fpsLimit)
                    fpsIndex = i;
            }
            changed = false;
            if (selector(cx, iy + 104.0f, cw, 44.0f, "Frame rate limit", fpsOptions, fpsIndex, changed))
            {
                s.fpsLimit = fpsValues[fpsIndex];
            }
            if (changed)
            {
                applyVideo();
                save();
            }

            const std::vector<std::string> aspectOptions = {
                "4:3 (original pixel aspect)",
                "16:9 stretch (full widescreen, no bars)",
                "16:9 crop (widescreen, crops top and bottom)",
                "Stretch to window"};
            changed = false;
            if (selector(cx, iy + 156.0f, cw, 44.0f, "Screen shape", aspectOptions, s.aspectMode, changed))
            {
                applyVideo();
                save();
            }

            const std::vector<std::string> scalerOptions = {
                "Nearest (sharp pixels)",
                "Bilinear (smooth)",
                "Bicubic + RCAS sharpening (spatial)"};
            changed = false;
            if (selector(cx, iy + 208.0f, cw, 44.0f, "Upscaling filter", scalerOptions, s.scaler, changed))
            {
                applyVideo();
                save();
            }

            changed = false;
            if (floatSlider(cx, iy + 260.0f, cw, 44.0f, "RCAS sharpening", s.sharpness, 0.0f, 1.0f, 0.05f, s.scaler == 2, changed))
            {
                applyVideo();
                save();
            }

            const float noteY = iy + 316.0f;
            card(cx, noteY, cw, 74.0f, Color{25, 28, 38, 255}, Color{48, 52, 66, 255});
            wrapped("The game renders at its original 640x448 framebuffer. A 16:9 shape stretches it to fill a 1280x720, 1080p, 1440p or 4K window at 60 fps. The Bicubic + RCAS filter runs in OpenGL as a spatial upscaler; it is not AMD FSR 4 or NVIDIA DLSS 5. Open the Upscalers tab for their status.", cx + 14.0f, noteY + 10.0f, cw - 28.0f, 13.0f, kMuted, 18.0f, 3);
        }

        void LauncherUi::drawControlsTab(float cx, float cy, float cw, float ch, int iy)
        {
            (void)ch;
            text("Controls", cx, cy, 28.0f, kText, true);
            text("DualSense, Xbox and Switch Pro pads use raylib / GLFW gamepad mappings. Keyboard fallback always works.", cx, cy + 36.0f, 14.0f, kMuted);

            card(cx, iy, cw, 54.0f, Color{25, 28, 38, 255}, kBorder);
            std::string padText = "No gamepad detected. Connect a DualSense, Xbox or Switch Pro controller and restart, or use the keyboard.";
            if (gamepad >= 0)
            {
                const char *name = GetGamepadName(gamepad);
                padText = "Detected: " + std::string(name && name[0] ? name : "Unknown controller") + " (gamepad " + std::to_string(gamepad) + ")";
            }
            text("CONTROLLER", cx + 14.0f, iy + 8.0f, 11.0f, kAccent, true);
            textClipped(padText.c_str(), cx + 14.0f, iy + 25.0f, 14.0f, gamepad >= 0 ? kGreen : kYellow, cw - 28.0f);

            bool changed = false;
            const std::vector<std::string> layoutOptions = {
                "Xbox / DualSense (bottom button = Cross)",
                "Nintendo labels (Switch Pro A = Cross)"};
            if (selector(cx, iy + 66.0f, cw, 44.0f, "Face button layout", layoutOptions, s.padLayout, changed))
            {
                applyPad();
                save();
            }
            changed = false;
            if (intSlider(cx, iy + 118.0f, cw, 44.0f, "Stick deadzone", s.padDeadzone, 0, 40, 1, "%", changed))
            {
                applyPad();
                save();
            }
            changed = false;
            if (intSlider(cx, iy + 170.0f, cw, 44.0f, "Stick sensitivity", s.padSensitivity, 50, 200, 5, "%", changed))
            {
                applyPad();
                save();
            }
            changed = false;
            if (checkbox(cx, iy + 222.0f, cw, 44.0f, "Invert Y axis", nullptr, s.padInvertY, changed))
            {
                applyPad();
                save();
            }

            const float infoY = iy + 280.0f;
            card(cx, infoY, cw, 128.0f, Color{25, 28, 38, 255}, Color{48, 52, 66, 255});
            const char *lines[5] = {
                "DualSense: USB or Bluetooth; touches, sticks, triggers (L2/R2) and face buttons map to the PS2 pad. Rumble follows the game.",
                "Xbox: Xbox One / Series pads map through XInput. Switch Pro: pair over Bluetooth and select Nintendo labels for A/B/X/Y.",
                "If a pad is not detected, connect it before starting the game, or use Steam Input / XOutput as an XInput wrapper.",
                "Left stick / D-pad: move.  Cross: attack / confirm.  Circle: jump / cancel.  Square: grapple.  Triangle: interaction.",
                "L1 / R1 and L2 / R2: attacks and dodge.  L3 / R3: lock-on and camera.  Start: pause.  Select / F1: open this launcher.",
            };
            for (int i = 0; i < 5; ++i)
                textClipped(lines[i], cx + 14.0f, infoY + 10.0f + i * 22.0f, 12.0f, kMuted, cw - 28.0f);
        }

        void LauncherUi::drawCheatsTab(float cx, float cy, float cw, float ch, int iy)
        {
            (void)ch;
            text("Cheats", cx, cy, 28.0f, kText, true);
            text("CodeBreaker (USA, SLUS-21306) cheats. Instruction cheats run as runtime hooks in the recompiled code; unlock cheats write game memory each frame.", cx, cy + 36.0f, 14.0f, kMuted);

            const float colW = (cw - 24.0f) * 0.5f;
            const float rightX = cx + colW + 24.0f;
            const float rowH = 56.0f;
            const float step = 62.0f;

            text("PLAYER", cx + 4.0f, iy, 12.0f, kAccent, true);
            text("UNLOCKS & PROGRESS", rightX + 4.0f, iy, 12.0f, kAccent, true);
            const float ry = iy + 24.0f;

            struct CheatItem
            {
                const char *label;
                const char *sub;
                bool *value;
            };
            const CheatItem left[6] = {
                {"Infinite Health", "Health stays at its maximum value", &s.cheatInfiniteHealth},
                {"Infinite Spirit", "Spirit gauge does not drain", &s.cheatInfiniteSpirit},
                {"Max Link Charge", "Link Charge gauge stays full", &s.cheatMaxLinkCharge},
                {"Infinite Souls Usage", "Souls are not consumed", &s.cheatInfiniteSouls},
                {"Extra Souls", "Earn more souls from enemies", &s.cheatExtraSouls},
                {"Quick Max Souls", "Reach the soul cap at once", &s.cheatQuickMaxSouls},
            };
            const CheatItem right[6] = {
                {"Unlock All Cheats", "Opens every in-game cheat", &s.cheatUnlockAllCheats},
                {"Unlock All Comics", "All comic covers", &s.cheatUnlockComics},
                {"Unlock All Movies", "All movies", &s.cheatUnlockMovies},
                {"Unlock All Gallery", "All gallery entries", &s.cheatUnlockGallery},
                {"Max Specials", "Bike, Shotgun, Link, Spirit, Health", &s.cheatMaxSpecials},
                {"Max New Moves", "Light, Heavy and Fire moves", &s.cheatMaxMoves},
            };
            bool anyChanged = false;
            for (int i = 0; i < 6; ++i)
            {
                bool changed = false;
                if (checkbox(cx, ry + i * step, colW, rowH, left[i].label, left[i].sub, *left[i].value, changed))
                    anyChanged = true;
                changed = false;
                if (checkbox(rightX, ry + i * step, colW, rowH, right[i].label, right[i].sub, *right[i].value, changed))
                    anyChanged = true;
            }
            if (anyChanged)
            {
                applyCheatSettings(s);
                if (s.hasCheatEnabled())
                    achievementsNotifyCasual("cheats");
                save();
            }

            const float noteY = ry + 6 * step + 6.0f;
            card(cx, noteY, cw, 42.0f, Color{34, 29, 22, 235}, Color{96, 68, 36, 255});
            textClipped("Using any cheat marks achievements and RetroAchievements as casual in RecompLauncher for this session.", cx + 14.0f, noteY + 12.0f, 13.0f, kYellow, cw - 28.0f);
        }

        void LauncherUi::drawModsTab(float cx, float cy, float cw, float ch)
        {
            (void)ch;
            text("Mods", cx, cy, 28.0f, kText, true);
            const std::filesystem::path modsDir = st.dataDir / "mods";
            wrapped("Read-only overlay mods. Each folder in the mods directory is one mod; files inside it replace game files by path from the disc root (for example GR.ARC or DATA/...). Enable a mod to apply it live.", cx, cy + 36.0f, cw, 13.0f, kMuted, 18.0f, 2);

            const float listY = cy + 80.0f;
            const float rowH = 60.0f;
            const float step = 66.0f;
            if (!st.mods || st.mods->empty())
            {
                card(cx, listY + 4.0f, cw, 196.0f, Color{24, 27, 37, 255}, kBorder);
                text("No mods installed yet", cx + 200.0f, listY + 26.0f, 20.0f, kText, true);
                textClipped("Create a folder under the mods directory, put your replacement files inside it,", cx + 36.0f, listY + 68.0f, 14.0f, kMuted, cw - 72.0f);
                textClipped("and add an optional mod.json with name, version, author and description.", cx + 36.0f, listY + 90.0f, 14.0f, kMuted, cw - 72.0f);
                textClipped("Example: mods/HD Textures/GR.ARC  replaces the disc's GR.ARC.", cx + 36.0f, listY + 122.0f, 14.0f, kAccentSoft, cw - 72.0f);
                textClipped(("Mods folder: " + modsDir.generic_string()).c_str(), cx + 36.0f, listY + 152.0f, 13.0f, kMuted, cw - 72.0f);
            }
            else
            {
                const int total = static_cast<int>(st.mods->size());
                const int shown = std::min(total, 5);
                bool anyChanged = false;
                for (int i = 0; i < shown; ++i)
                {
                    ModInfo &mod = (*st.mods)[i];
                    std::string label = mod.name;
                    if (!mod.version.empty())
                        label += "  v" + mod.version;
                    std::string sub = mod.id + " -> " + mod.description;
                    bool changed = false;
                    if (checkbox(cx, listY + i * step, cw, rowH, label.c_str(), sub.c_str(), mod.enabled, changed))
                        anyChanged = true;
                    if (changed)
                    {
                        s.modsEnabled = enabledModsCsv(*st.mods);
                        applyModOverlays(*st.runtime, modsDir, *st.mods);
                        save();
                    }
                }
                if (total > shown)
                    text(("+ " + std::to_string(total - shown) + " more mods in the folder (all are still applied when enabled)").c_str(), cx + 8.0f, listY + shown * step + 4.0f, 13.0f, kMuted);
            }

            const float btnY = listY + 5 * step + 12.0f;
            if (button(cx, btnY, 240.0f, 40.0f, "Rescan mods folder", false))
            {
                if (st.rescanMods)
                    st.rescanMods();
                save();
            }
            textClipped(("Folder: " + modsDir.generic_string() + "    (reloads mod.json files and re-applies overlays)").c_str(), cx + 254.0f, btnY + 11.0f, 12.0f, kMuted, cw - 254.0f);
            wrapped("Overlays are checked before the game folder for disc reads. They never modify the original disc files, and disabling a mod restores the original file on the next read.", cx, btnY + 52.0f, cw, 12.0f, kDim, 17.0f, 2);
        }

        void LauncherUi::drawUpscalersTab(float cx, float cy, float cw, float ch, int iy)
        {
            (void)ch;
            text("Upscalers", cx, cy, 28.0f, kText, true);
            textClipped(("Detected GPU: " + st.upscalers.gpuName + "  (" + st.upscalers.gpuVendor + ")").c_str(), cx, cy + 36.0f, 14.0f, kAccentSoft, cw);

            struct UpscalerCard
            {
                const char *name;
                const char *badge;
                Color badgeColor;
                std::string status;
                bool available;
            };
            const UpscalerCard cards[3] = {
                {"AMD FSR 4", "UNAVAILABLE IN THIS BUILD", kRed, st.upscalers.fsr4Status, false},
                {"NVIDIA DLSS 5", "UNAVAILABLE IN THIS BUILD", kRed, st.upscalers.dlss5Status, false},
                {"Built-in Bicubic + RCAS", "AVAILABLE", kGreen, st.upscalers.spatialStatus, true},
            };
            const float cardH = 112.0f;
            const float gap = 10.0f;
            for (int i = 0; i < 3; ++i)
            {
                const float y = iy + i * (cardH + gap);
                card(cx, y, cw, cardH, kPanel2, cards[i].available ? Color{54, 96, 68, 255} : Color{74, 54, 60, 255});
                text(cards[i].name, cx + 18.0f, y + 14.0f, 19.0f, kText, true);
                const Vector2 bm = measure(cards[i].badge, 11.0f, true);
                const float bw = bm.x / scale + 22.0f;
                const float bx = cx + cw - bw - 16.0f;
                DrawRectangleRounded(R(bx, y + 14.0f, bw, 24.0f), 0.5f, 8, Color{34, 38, 50, 255});
                DrawRectangleRoundedLinesEx(R(bx, y + 14.0f, bw, 24.0f), 0.5f, 8, std::max(1.0f, S(1.0f)), cards[i].badgeColor);
                textCentered(cards[i].badge, bx, y + 19.0f, bw, 11.0f, cards[i].badgeColor, true);
                wrapped(cards[i].status, cx + 18.0f, y + 46.0f, cw - 36.0f, 13.0f, kMuted, 18.0f, 3);
                if (cards[i].available)
                {
                    if (button(cx + 18.0f, y + 74.0f, 200.0f, 30.0f, "Open Video settings", false))
                    {
                        tab = 1;
                        focus = 0;
                        focusCount = 0;
                        s.lastTab = tab;
                    }
                }
            }
        }

        void LauncherUi::drawAchievementsTab(float cx, float cy, float cw, float ch)
        {
            (void)ch;
            text("Achievements", cx, cy, 28.0f, kText, true);
            const bool connected = achievementsConnected();
            const std::string status = connected
                                           ? "Connected to RecompLauncher. Unlocks this session sync to your account."
                                           : "Not connected. Launch from RecompLauncher to sync achievements and RetroAchievements.";
            textClipped(status.c_str(), cx, cy + 36.0f, 14.0f, connected ? kGreen : kMuted, cw);

            const uint32_t mask = achievementsSessionUnlockedMask();
            int unlocked = 0;
            for (int i = 0; i < 10; ++i)
                unlocked += (mask & (1u << i)) ? 1 : 0;
            textRight(("Unlocked this session: " + std::to_string(unlocked) + " / 10").c_str(), cx + cw, cy + 6.0f, 15.0f, unlocked > 0 ? kAccentSoft : kMuted, true);

            const float listY = cy + 72.0f;
            const float colW = (cw - 20.0f) * 0.5f;
            const float rowH = 84.0f;
            const float step = 90.0f;
            for (int i = 0; i < 10; ++i)
            {
                const int col = i % 2;
                const int row = i / 2;
                const float x = cx + col * (colW + 20.0f);
                const float y = listY + row * step;
                const bool got = (mask & (1u << i)) != 0u;
                card(x, y, colW, rowH, got ? Color{32, 38, 39, 250} : kPanel2, got ? Color{64, 112, 80, 255} : Color{46, 50, 64, 255});
                DrawRectangleRounded(R(x + 10.0f, y + 12.0f, 28.0f, 28.0f), 0.5f, 8, got ? Color{52, 108, 68, 255} : Color{44, 48, 62, 255});
                textCentered(got ? "OK" : "..", x + 10.0f, y + 18.0f, 28.0f, 10.0f, got ? kGreen : kDim, true);
                textClipped(kAchievements[i].title, x + 48.0f, y + 10.0f, 16.0f, kText, colW - 142.0f, true);
                const char *badge = got ? "UNLOCKED" : "LOCKED";
                const Color badgeC = got ? kGreen : kDim;
                const float bw = 78.0f;
                const float bx = x + colW - bw - 12.0f;
                DrawRectangleRounded(R(bx, y + 11.0f, bw, 22.0f), 0.5f, 8, Color{32, 36, 47, 255});
                DrawRectangleRoundedLinesEx(R(bx, y + 11.0f, bw, 22.0f), 0.5f, 8, std::max(1.0f, S(1.0f)), got ? Color{64, 112, 80, 255} : Color{62, 68, 84, 255});
                textCentered(badge, bx, y + 15.0f, bw, 10.0f, badgeC, true);
                wrapped(kAchievements[i].desc, x + 48.0f, y + 36.0f, colW - 62.0f, 12.0f, kMuted, 16.0f, 2);
            }
        }

        void LauncherUi::drawAboutTab(float cx, float cy, float cw, float ch)
        {
            (void)ch;
            text("About", cx, cy, 28.0f, kText, true);
            text("Ghost Rider Recomp v0.1.0  -  clean-room native PC recompilation of Ghost Rider (PS2, SLUS-21306, USA).", cx, cy + 36.0f, 14.0f, kAccentSoft);

            float y = cy + 74.0f;
            card(cx, y, cw, 118.0f, Color{25, 28, 38, 255}, kBorder);
            text("CLEAN-ROOM NOTICE", cx + 16.0f, y + 12.0f, 12.0f, kAccent, true);
            wrapped("This project contains no game code, disc image, ELF, IOP modules, music, movies or other game assets. You must supply your own legally dumped copy of Ghost Rider (USA). The prepare step reads that disc dump and copies the files into your data folder, and the launcher extracts the disc files only on your PC.", cx + 16.0f, y + 32.0f, cw - 32.0f, 13.0f, kMuted, 18.0f, 4);
            y += 132.0f;

            card(cx, y, cw, 166.0f, Color{25, 28, 38, 255}, kBorder);
            text("FEATURES", cx + 16.0f, y + 12.0f, 12.0f, kAccent, true);
            const char *features[5] = {
                "In-game launcher: Play, Video, Controls, Cheats, Mods, Upscalers, Achievements and About tabs.",
                "Video: 1280x720 up to 4K UHD, 60 fps pacing, 16:9 widescreen framing, fullscreen, vsync, nearest/bilinear/bicubic+RCAS.",
                "Controls: DualSense, Xbox and Switch Pro gamepad support with layout choice, deadzone, sensitivity and Y inversion.",
                "Cheats: twelve CodeBreaker cheats, including instruction hooks and memory unlock patches, toggle live from the menu.",
                "Mods: read-only folder overlay loader with live enable/disable; achievements: Recomp Achievements SDK with launcher sync.",
            };
            for (int i = 0; i < 5; ++i)
                textClipped(features[i], cx + 16.0f, y + 36.0f + i * 24.0f, 13.0f, kMuted, cw - 32.0f);
            y += 180.0f;

            card(cx, y, cw, 132.0f, Color{25, 28, 38, 255}, kBorder);
            text("UPSCALERS", cx + 16.0f, y + 12.0f, 12.0f, kAccent, true);
            wrapped("FSR 4 and DLSS 5 are not included as active options: the AMD FSR 4 SDK needs a D3D12/Vulkan present path and signed AMD DLLs, and DLSS 5 is partner-only with RTX 50 hardware. This build is honest about that instead of showing inactive switches. Bicubic + RCAS is a built-in spatial filter derived from AMD FidelityFX FSR 1.", cx + 16.0f, y + 32.0f, cw - 32.0f, 13.0f, kMuted, 18.0f, 4);
            y += 144.0f;

            text("CREDITS & LICENSE", cx + 4.0f, y, 12.0f, kAccent, true);
            wrapped("GPL-3.0. Based on ZarathosRecomp and PS2Recomp (GPL-3.0). Uses raylib (zlib), FFmpeg (LGPL/GPL per build), Recomp Achievements SDK and rcheevos (MIT), and AMD FidelityFX FSR 1 RCAS reference (MIT). Source: github.com/fredwurd/ghost-rider-recomp", cx + 4.0f, y + 20.0f, cw - 8.0f, 12.0f, kDim, 17.0f, 3);
        }

        void LauncherUi::draw()
        {
            // Overlay background.
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), kOverlay);
            drawHeader();
            drawSidebar();

            // Content panel.
            const float px = 254.0f;
            const float py = 92.0f;
            const float pw = 998.0f;
            const float ph = 598.0f;
            card(px, py, pw, ph, kPanel, kBorder);
            const float cx = px + 24.0f;
            const float cy = py + 20.0f;
            const float cw = pw - 48.0f;
            const float ch = ph - 40.0f;
            const float iy = cy + 66.0f;

            gamepad = -1;
            for (int g = 0; g < 4; ++g)
            {
                if (IsGamepadAvailable(g))
                {
                    gamepad = g;
                    break;
                }
            }
            if (gamepad < 0)
                gamepad = -1;

            const bool upKey = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
            const bool downKey = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
            const bool leftKey = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
            const bool rightKey = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
            bool padUp = false, padDown = false, padLeft = false, padRight = false;
            bool padActivate = false, padBack = false, padPrev = false, padNext = false;
            if (gamepad >= 0)
            {
                padUp = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_LEFT_FACE_UP);
                padDown = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_LEFT_FACE_DOWN);
                padLeft = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
                padRight = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
                padActivate = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
                padBack = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
                padPrev = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
                padNext = IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
            }
            navUp = upKey || padUp;
            navDown = downKey || padDown;
            navLeft = leftKey || padLeft;
            navRight = rightKey || padRight;
            navActivate = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) || padActivate;
            navBack = IsKeyPressed(KEY_BACKSPACE) || padBack;
            tabPrev = IsKeyPressed(KEY_Q) || padPrev;
            tabNext = IsKeyPressed(KEY_E) || padNext;

            if (padPrev || padNext)
            {
                tab = (tab + (padNext ? 1 : -1) + 8) % 8;
                focus = 0;
                focusCount = 0;
                s.lastTab = tab;
                mouseActive = false;
            }

            focusCount = 0;
            if (tab == 0) drawPlayTab(cx, cy, cw, ch);
            else if (tab == 1) drawVideoTab(cx, cy, cw, ch, static_cast<int>(iy));
            else if (tab == 2) drawControlsTab(cx, cy, cw, ch, static_cast<int>(iy));
            else if (tab == 3) drawCheatsTab(cx, cy, cw, ch, static_cast<int>(iy));
            else if (tab == 4) drawModsTab(cx, cy, cw, ch);
            else if (tab == 5) drawUpscalersTab(cx, cy, cw, ch, static_cast<int>(iy));
            else if (tab == 6) drawAchievementsTab(cx, cy, cw, ch);
            else drawAboutTab(cx, cy, cw, ch);

            if (focusCount > 0)
            {
                const int before = focus;
                if (navDown)
                    focus = (focus + 1) % focusCount;
                else if (navUp)
                    focus = (focus - 1 + focusCount) % focusCount;
                if (before != focus)
                    mouseActive = false;
                focus = std::clamp(focus, 0, focusCount - 1);
            }
            else
            {
                focus = 0;
            }

            // Footer.
            DrawRectangle(S(0), S(700), S(kCanvasW), S(20), Color{11, 13, 18, 255});
            text("F1 / ESC / Select: close & resume     Mouse or D-pad: navigate     Enter / A: toggle     Left / Right: adjust     Q / E or LB / RB: tabs     F11 / F12 work while playing", 28.0f, 704.0f, 11.0f, kDim);

            // Close menu on back / close button press.
            if (navBack)
            {
                st.menuOpen = false;
            }
        }
    };

    double nowSeconds()
    {
        return static_cast<double>(std::time(nullptr));
    }
}

namespace ghostrider
{
    void launcherUiInit(PS2Runtime &runtime, void *userData)
    {
        (void)runtime;
        (void)userData;
        if (!g_impl)
            g_impl = std::make_unique<UiImpl>();
        g_impl->fontsLoaded = false;
        g_impl->padOverrideApplied = false;
        const char *regularPath = "C:/Windows/Fonts/segoeui.ttf";
        const char *boldPath = "C:/Windows/Fonts/segoeuib.ttf";
        std::error_code ec;
        if (std::filesystem::exists(regularPath, ec) && std::filesystem::exists(boldPath, ec))
        {
            const Font f = LoadFontEx(regularPath, 32, nullptr, 0);
            const Font b = LoadFontEx(boldPath, 32, nullptr, 0);
            if (IsFontValid(f) && IsFontValid(b))
            {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                SetTextureFilter(b.texture, TEXTURE_FILTER_BILINEAR);
                g_impl->font = f;
                g_impl->bold = b;
                g_impl->fontsLoaded = true;
            }
            else
            {
                if (IsFontValid(f))
                    UnloadFont(f);
                if (IsFontValid(b))
                    UnloadFont(b);
            }
        }
        HideCursor();
    }

    void launcherUiShutdown(PS2Runtime &runtime, void *userData)
    {
        (void)runtime;
        (void)userData;
        ps2_stubs::clearPadOverrideState();
        if (g_impl)
        {
            if (g_impl->fontsLoaded)
            {
                UnloadFont(g_impl->font);
                UnloadFont(g_impl->bold);
                g_impl->fontsLoaded = false;
            }
            g_impl.reset();
        }
    }

    void launcherUiDraw(PS2Runtime &runtime, void *userData)
    {
        auto *st = static_cast<LauncherUiState *>(userData);
        if (!st || !st->settings || !g_impl)
            return;
        Settings &s = *st->settings;

        // Frame work that must run even while the menu is closed: cheat memory
        // patches, achievement rules and casual marking.
        uint8_t *rdram = runtime.memory().getRDRAM();
        const bool anyCheat = cheatsTick(rdram);
        static bool casualSent = false;
        if (anyCheat && !casualSent)
        {
            achievementsNotifyCasual("cheats");
            casualSent = true;
        }
        achievementsTick(rdram);

        int gamepad = -1;
        for (int g = 0; g < 4; ++g)
        {
            if (IsGamepadAvailable(g))
            {
                gamepad = g;
                break;
            }
        }

        const bool keyF1 = IsKeyPressed(KEY_F1);
        const bool keyEsc = IsKeyPressed(KEY_ESCAPE);
        const bool keyF11 = IsKeyPressed(KEY_F11);
        bool toggleMenu = keyF1 || keyEsc;
        if (gamepad >= 0 && IsGamepadButtonPressed(gamepad, GAMEPAD_BUTTON_MIDDLE_LEFT))
            toggleMenu = true;

        if (keyF11 && !st->menuOpen)
        {
            s.fullscreen = !s.fullscreen;
            PS2Runtime::VideoOptions vo;
            vo.width = s.width;
            vo.height = s.height;
            vo.fullscreen = s.fullscreen;
            vo.vsync = s.vsync;
            vo.fpsLimit = s.fpsLimit;
            vo.aspectMode = s.aspectMode;
            vo.scaler = s.scaler;
            vo.sharpness = s.sharpness;
            runtime.applyVideoOptions(vo);
            if (st->saveNow)
                st->saveNow();
        }

        if (IsKeyPressed(KEY_F12) && !st->menuOpen)
        {
            std::error_code ec;
            const std::filesystem::path dir = st->dataDir / "screenshots";
            std::filesystem::create_directories(dir, ec);
            char name[64]{};
            std::time_t t = std::time(nullptr);
            std::tm tmBuf{};
#if defined(_WIN32)
            localtime_s(&tmBuf, &t);
#else
            localtime_r(&t, &tmBuf);
#endif
            std::strftime(name, sizeof(name), "screenshot_%Y%m%d_%H%M%S.png", &tmBuf);
            const std::string path = (dir / name).generic_string();
            // Read the real GL framebuffer size. raylib's LoadImageFromScreen multiplies the
            // screen size by the desktop DPI scale on Windows, which pads the image with black.
            const int shotWidth = GetRenderWidth();
            const int shotHeight = GetRenderHeight();
            unsigned char *pixels = rlReadScreenPixels(shotWidth, shotHeight);
            if (pixels != nullptr)
            {
                Image shot{ pixels, shotWidth, shotHeight, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
                if (ExportImage(shot, path.c_str()))
                    std::printf("[ghostrider] screenshot saved: %s (%dx%d)\n", path.c_str(), shotWidth, shotHeight);
                else
                    std::printf("[ghostrider] screenshot failed: %s\n", path.c_str());
                UnloadImage(shot);
            }
            else
            {
                std::printf("[ghostrider] screenshot failed: %s\n", path.c_str());
            }
            std::fflush(stdout);
        }

        if (toggleMenu)
        {
            st->menuOpen = !st->menuOpen;
            if (st->menuOpen)
            {
                g_impl->openedAt = nowSeconds();
                g_impl->padOverrideApplied = true;
                runtime.setEmulationPaused(true);
                ps2_stubs::setPadOverrideState(0xFFFFu, 128u, 128u, 128u, 128u);
                ShowCursor();
                s.lastTab = std::clamp(s.lastTab, 0, 7);
            }
            else
            {
                g_impl->padOverrideApplied = false;
                ps2_stubs::clearPadOverrideState();
                runtime.setEmulationPaused(false);
                HideCursor();
                if (st->saveNow)
                    st->saveNow();
            }
        }

        if (!st->menuOpen)
        {
            if (g_impl->padOverrideApplied)
            {
                g_impl->padOverrideApplied = false;
                ps2_stubs::clearPadOverrideState();
                runtime.setEmulationPaused(false);
                HideCursor();
            }
            return;
        }

        // Pad override blocks game input while the launcher is open.
        ps2_stubs::setPadOverrideState(0xFFFFu, 128u, 128u, 128u, 128u);
        runtime.setEmulationPaused(true);

        {
            LauncherUi ui(*st);
            ui.draw();
        }
        if (!st->menuOpen)
        {
            g_impl->padOverrideApplied = false;
            ps2_stubs::clearPadOverrideState();
            runtime.setEmulationPaused(false);
            HideCursor();
            if (st->saveNow)
                st->saveNow();
        }
    }
}
