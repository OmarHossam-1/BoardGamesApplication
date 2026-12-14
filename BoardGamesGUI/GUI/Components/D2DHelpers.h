#pragma once

#include "Application/Theme.h"
#include <d2d1.h>
#include <dwrite.h>
#include <string>

namespace bv::ui {

    struct RectF {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;

        bool contains(float px, float py) const {
            return px >= x && px <= (x + w) && py >= y && py <= (y + h);
        }

        D2D1_RECT_F d2d() const { return D2D1::RectF(x, y, x + w, y + h); }
        D2D1_ROUNDED_RECT rounded(float r) const { return D2D1::RoundedRect(d2d(), r, r); }
    };

    enum class FontStyleId {
        Hero,       // 34 Bold
        Title,      // 24 Bold
        Heading,    // 19 SemiBold
        Subhead,    // 15 SemiBold
        Body,       // 13.5 Regular
        BodyBold,   // 13.5 SemiBold
        Small,      // 11.5 Regular
        Badge,      // 10.5 Bold
        BoardLarge, // 34 Bold
        BoardMed,   // 24 Bold
        BoardSmall  // 17 Bold
    };

    enum class ButtonVariant {
        PrimaryTeal,
        AccentOrange,
        Secondary,
        Ghost,
        Danger
    };

    enum class IconKind {
        Home,
        AllGames,
        Individual,
        Group,
        Classic,
        Favorites,
        Recent,
        Settings,
        Search,
        HeartOutline,
        HeartFilled,
        SoundOn,
        SoundOff,
        Info,
        Back,
        Restart,
        Play
    };

    class D2DContext {
    public:
        D2DContext() = default;
        ~D2DContext();

        bool init_factories();
        bool ensure_render_target(HWND hwnd, UINT width, UINT height);
        void resize(UINT width, UINT height);
        void discard_device_resources();

        ID2D1HwndRenderTarget* rt() const { return rt_; }
        ID2D1SolidColorBrush* brush(D2D1_COLOR_F col);
        IDWriteTextFormat* font(FontStyleId id);

        void fill_round_rect(const RectF& r, float radius, D2D1_COLOR_F fill);
        void draw_round_rect(const RectF& r, float radius, D2D1_COLOR_F stroke, float strokeW = 1.2f);
        void fill_circle(float cx, float cy, float radius, D2D1_COLOR_F fill);
        void draw_circle(float cx, float cy, float radius, D2D1_COLOR_F stroke, float strokeW = 2.0f);

        void draw_text(
            const std::wstring& text,
            const RectF& r,
            FontStyleId fontId,
            D2D1_COLOR_F color,
            DWRITE_TEXT_ALIGNMENT hAlign = DWRITE_TEXT_ALIGNMENT_LEADING,
            DWRITE_PARAGRAPH_ALIGNMENT vAlign = DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
            bool wordWrap = true);

        void draw_button(
            const RectF& r,
            const std::wstring& label,
            ButtonVariant variant,
            bool hovered,
            bool disabled = false,
            float radius = 10.0f);

        void draw_badge(
            float x,
            float y,
            const std::wstring& label,
            D2D1_COLOR_F bg,
            D2D1_COLOR_F fg,
            float* outWidth = nullptr);

        void draw_icon(IconKind kind, float cx, float cy, float size, D2D1_COLOR_F color);
        void draw_bitmap_cover(ID2D1Bitmap* bmp, const RectF& dest, float opacity = 1.0f);

    private:
        ID2D1Factory* d2dFactory_ = nullptr;
        IDWriteFactory* dwFactory_ = nullptr;
        ID2D1HwndRenderTarget* rt_ = nullptr;
        ID2D1SolidColorBrush* sharedBrush_ = nullptr;
        IDWriteTextFormat* fonts_[11]{};
        IDWriteInlineObject* ellipsisSigns_[11]{};
    };

} // namespace bv::ui
