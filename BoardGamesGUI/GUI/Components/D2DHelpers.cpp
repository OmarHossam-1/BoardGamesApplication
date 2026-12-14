#include "D2DHelpers.h"
#include <algorithm>
#include <cmath>

namespace bv::ui {

    D2DContext::~D2DContext() {
        discard_device_resources();
        for (auto*& e : ellipsisSigns_) {
            if (e) { e->Release(); e = nullptr; }
        }
        for (auto*& f : fonts_) {
            if (f) { f->Release(); f = nullptr; }
        }
        if (dwFactory_) { dwFactory_->Release(); dwFactory_ = nullptr; }
        if (d2dFactory_) { d2dFactory_->Release(); d2dFactory_ = nullptr; }
    }

    bool D2DContext::init_factories() {
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory_))) {
            return false;
        }
        if (FAILED(DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(&dwFactory_)))) {
            return false;
        }

        struct Spec { float sz; DWRITE_FONT_WEIGHT wt; };
        const Spec specs[11] = {
            { 34.0f, DWRITE_FONT_WEIGHT_BOLD },      // Hero
            { 24.0f, DWRITE_FONT_WEIGHT_BOLD },      // Title
            { 19.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD }, // Heading
            { 15.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD }, // Subhead
            { 13.5f, DWRITE_FONT_WEIGHT_NORMAL },    // Body
            { 13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD }, // BodyBold
            { 11.5f, DWRITE_FONT_WEIGHT_NORMAL },    // Small
            { 10.5f, DWRITE_FONT_WEIGHT_BOLD },      // Badge
            { 34.0f, DWRITE_FONT_WEIGHT_BOLD },      // BoardLarge
            { 24.0f, DWRITE_FONT_WEIGHT_BOLD },      // BoardMed
            { 17.0f, DWRITE_FONT_WEIGHT_BOLD }       // BoardSmall
        };

        for (int i = 0; i < 11; ++i) {
            if (FAILED(dwFactory_->CreateTextFormat(
                L"Segoe UI",
                nullptr,
                specs[i].wt,
                DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,
                specs[i].sz,
                L"en-us",
                &fonts_[i]))) {
                return false;
            }
            dwFactory_->CreateEllipsisTrimmingSign(fonts_[i], &ellipsisSigns_[i]);
        }
        return true;
    }

    bool D2DContext::ensure_render_target(HWND hwnd, UINT width, UINT height) {
        if (rt_) return true;
        D2D1_SIZE_U sz = D2D1::SizeU(std::max<UINT>(1, width), std::max<UINT>(1, height));
        D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties();
        rtProps.dpiX = 96.0f;
        rtProps.dpiY = 96.0f;
        HRESULT hr = d2dFactory_->CreateHwndRenderTarget(
            rtProps,
            D2D1::HwndRenderTargetProperties(hwnd, sz),
            &rt_);
        if (FAILED(hr) || !rt_) return false;
        rt_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
        rt_->CreateSolidColorBrush(theme::MainText, &sharedBrush_);
        return true;
    }

    void D2DContext::resize(UINT width, UINT height) {
        if (rt_) {
            rt_->Resize(D2D1::SizeU(std::max<UINT>(1, width), std::max<UINT>(1, height)));
        }
    }

    void D2DContext::discard_device_resources() {
        if (sharedBrush_) { sharedBrush_->Release(); sharedBrush_ = nullptr; }
        if (rt_) { rt_->Release(); rt_ = nullptr; }
    }

    ID2D1SolidColorBrush* D2DContext::brush(D2D1_COLOR_F col) {
        if (!sharedBrush_ && rt_) {
            rt_->CreateSolidColorBrush(col, &sharedBrush_);
        }
        if (sharedBrush_) {
            sharedBrush_->SetColor(col);
        }
        return sharedBrush_;
    }

    IDWriteTextFormat* D2DContext::font(FontStyleId id) {
        return fonts_[static_cast<int>(id)];
    }

    void D2DContext::fill_round_rect(const RectF& r, float radius, D2D1_COLOR_F fill) {
        if (!rt_) return;
        rt_->FillRoundedRectangle(r.rounded(radius), brush(fill));
    }

    void D2DContext::draw_round_rect(const RectF& r, float radius, D2D1_COLOR_F stroke, float strokeW) {
        if (!rt_) return;
        rt_->DrawRoundedRectangle(r.rounded(radius), brush(stroke), strokeW);
    }

    void D2DContext::fill_circle(float cx, float cy, float radius, D2D1_COLOR_F fill) {
        if (!rt_) return;
        rt_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush(fill));
    }

    void D2DContext::draw_circle(float cx, float cy, float radius, D2D1_COLOR_F stroke, float strokeW) {
        if (!rt_) return;
        rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush(stroke), strokeW);
    }

    void D2DContext::draw_text(
        const std::wstring& text,
        const RectF& r,
        FontStyleId fontId,
        D2D1_COLOR_F color,
        DWRITE_TEXT_ALIGNMENT hAlign,
        DWRITE_PARAGRAPH_ALIGNMENT vAlign,
        bool wordWrap) {
        if (!rt_) return;
        auto* fmt = font(fontId);
        if (!fmt) return;
        fmt->SetTextAlignment(hAlign);
        fmt->SetParagraphAlignment(vAlign);
        fmt->SetWordWrapping(wordWrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);

        int idx = static_cast<int>(fontId);
        DWRITE_TRIMMING trim{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
        fmt->SetTrimming(&trim, (!wordWrap) ? ellipsisSigns_[idx] : nullptr);

        rt_->DrawText(
            text.c_str(),
            static_cast<UINT32>(text.size()),
            fmt,
            r.d2d(),
            brush(color),
            D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    void D2DContext::draw_button(
        const RectF& r,
        const std::wstring& label,
        ButtonVariant variant,
        bool hovered,
        bool disabled,
        float radius) {

        D2D1_COLOR_F bg = theme::CardBg;
        D2D1_COLOR_F border = theme::Border;
        D2D1_COLOR_F fg = theme::MainText;

        switch (variant) {
        case ButtonVariant::PrimaryTeal:
            bg = hovered ? theme::BrightTeal : theme::PrimaryTeal;
            border = bg;
            fg = theme::rgba(0x0B1320);
            break;
        case ButtonVariant::AccentOrange:
            bg = hovered ? theme::rgba(0xFFC373) : theme::AccentOrange;
            border = bg;
            fg = theme::rgba(0x111722);
            break;
        case ButtonVariant::Secondary:
            bg = hovered ? theme::CardHoverBg : theme::SecondaryBg;
            border = hovered ? theme::PrimaryTeal : theme::Border;
            fg = theme::MainText;
            break;
        case ButtonVariant::Ghost:
            bg = hovered ? theme::rgba(0x20C9A6, 0.14f) : theme::rgba(0x000000, 0.0f);
            border = hovered ? theme::rgba(0x20C9A6, 0.35f) : theme::rgba(0x000000, 0.0f);
            fg = hovered ? theme::MainText : theme::SecondaryText;
            break;
        case ButtonVariant::Danger:
            bg = hovered ? theme::rgba(0xFF5E7A, 0.25f) : theme::rgba(0xFF5E7A, 0.14f);
            border = theme::DangerRed;
            fg = theme::MainText;
            break;
        }

        if (disabled) {
            bg.a *= 0.4f;
            border.a *= 0.4f;
            fg = theme::rgba(0xA8B4C8, 0.5f);
        }

        if (bg.a > 0.01f) fill_round_rect(r, radius, bg);
        if (border.a > 0.01f) draw_round_rect(r, radius, border, 1.2f);
        draw_text(label, r, FontStyleId::BodyBold, fg, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
    }

    void D2DContext::draw_badge(
        float x,
        float y,
        const std::wstring& label,
        D2D1_COLOR_F bg,
        D2D1_COLOR_F fg,
        float* outWidth) {
        float w = static_cast<float>(label.size()) * 7.2f + 18.0f;
        float h = 22.0f;
        RectF r{ x, y, w, h };
        fill_round_rect(r, 11.0f, bg);
        draw_text(label, r, FontStyleId::Badge, fg, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        if (outWidth) *outWidth = w;
    }

    void D2DContext::draw_icon(IconKind kind, float cx, float cy, float size, D2D1_COLOR_F color) {
        if (!rt_) return;
        float r = size * 0.42f;
        auto* b = brush(color);
        float sw = 1.8f;

        switch (kind) {
        case IconKind::Home: {
            rt_->DrawLine(D2D1::Point2F(cx - r, cy - r * 0.1f), D2D1::Point2F(cx, cy - r), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx, cy - r), D2D1::Point2F(cx + r, cy - r * 0.1f), b, sw);
            rt_->DrawRectangle(D2D1::RectF(cx - r * 0.68f, cy - r * 0.1f, cx + r * 0.68f, cy + r * 0.85f), b, sw);
            break;
        }
        case IconKind::AllGames: {
            float g = r * 0.18f;
            float s = r * 0.72f;
            rt_->DrawRectangle(D2D1::RectF(cx - g - s, cy - g - s, cx - g, cy - g), b, sw);
            rt_->DrawRectangle(D2D1::RectF(cx + g, cy - g - s, cx + g + s, cy - g), b, sw);
            rt_->DrawRectangle(D2D1::RectF(cx - g - s, cy + g, cx - g, cy + g + s), b, sw);
            rt_->DrawRectangle(D2D1::RectF(cx + g, cy + g, cx + g + s, cy + g + s), b, sw);
            break;
        }
        case IconKind::Individual: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy - r * 0.35f), r * 0.42f, r * 0.42f), b, sw);
            rt_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - r * 0.72f, cy + r * 0.22f, cx + r * 0.72f, cy + r * 0.92f), 4, 4), b, sw);
            break;
        }
        case IconKind::Group: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - r * 0.35f, cy - r * 0.3f), r * 0.33f, r * 0.33f), b, sw);
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + r * 0.38f, cy - r * 0.25f), r * 0.28f, r * 0.28f), b, sw);
            rt_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - r * 0.88f, cy + r * 0.2f, cx + r * 0.18f, cy + r * 0.85f), 3, 3), b, sw);
            rt_->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx + r * 0.05f, cy + r * 0.25f, cx + r * 0.90f, cy + r * 0.85f), 3, 3), b, sw);
            break;
        }
        case IconKind::Classic: {
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.7f, cy - r * 0.7f), D2D1::Point2F(cx - r * 0.15f, cy - r * 0.15f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.15f, cy - r * 0.7f), D2D1::Point2F(cx - r * 0.7f, cy - r * 0.15f), b, sw);
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + r * 0.45f, cy + r * 0.45f), r * 0.32f, r * 0.32f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.9f, cy + r * 0.05f), D2D1::Point2F(cx + r * 0.9f, cy + r * 0.05f), b, 1.1f);
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.05f, cy - r * 0.9f), D2D1::Point2F(cx + r * 0.05f, cy + r * 0.9f), b, 1.1f);
            break;
        }
        case IconKind::Favorites:
        case IconKind::HeartOutline:
        case IconKind::HeartFilled: {
            ID2D1PathGeometry* geo = nullptr;
            if (d2dFactory_ && SUCCEEDED(d2dFactory_->CreatePathGeometry(&geo))) {
                ID2D1GeometrySink* sink = nullptr;
                if (SUCCEEDED(geo->Open(&sink))) {
                    sink->BeginFigure(D2D1::Point2F(cx, cy + r * 0.82f), D2D1_FIGURE_BEGIN_FILLED);
                    sink->AddBezier(D2D1::BezierSegment(
                        D2D1::Point2F(cx - r * 1.15f, cy + r * 0.1f),
                        D2D1::Point2F(cx - r * 0.9f, cy - r * 0.85f),
                        D2D1::Point2F(cx, cy - r * 0.32f)));
                    sink->AddBezier(D2D1::BezierSegment(
                        D2D1::Point2F(cx + r * 0.9f, cy - r * 0.85f),
                        D2D1::Point2F(cx + r * 1.15f, cy + r * 0.1f),
                        D2D1::Point2F(cx, cy + r * 0.82f)));
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->Close();
                    sink->Release();
                }
                if (kind == IconKind::HeartFilled || kind == IconKind::Favorites) {
                    if (kind == IconKind::HeartFilled) rt_->FillGeometry(geo, b);
                    else rt_->DrawGeometry(geo, b, sw);
                }
                else {
                    rt_->DrawGeometry(geo, b, sw);
                }
                geo->Release();
            }
            break;
        }
        case IconKind::Recent: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r * 0.85f, r * 0.85f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx, cy), D2D1::Point2F(cx, cy - r * 0.5f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx, cy), D2D1::Point2F(cx + r * 0.42f, cy + r * 0.25f), b, sw);
            break;
        }
        case IconKind::Settings: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r * 0.42f, r * 0.42f), b, sw);
            for (int k = 0; k < 8; ++k) {
                float a = k * 0.785398f;
                rt_->DrawLine(
                    D2D1::Point2F(cx + std::cos(a) * r * 0.62f, cy + std::sin(a) * r * 0.62f),
                    D2D1::Point2F(cx + std::cos(a) * r * 0.94f, cy + std::sin(a) * r * 0.94f),
                    b, sw);
            }
            break;
        }
        case IconKind::Search: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - r * 0.18f, cy - r * 0.18f), r * 0.58f, r * 0.58f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.25f, cy + r * 0.25f), D2D1::Point2F(cx + r * 0.85f, cy + r * 0.85f), b, sw + 0.4f);
            break;
        }
        case IconKind::SoundOn:
        case IconKind::SoundOff: {
            rt_->DrawRectangle(D2D1::RectF(cx - r * 0.85f, cy - r * 0.3f, cx - r * 0.35f, cy + r * 0.3f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.35f, cy - r * 0.3f), D2D1::Point2F(cx + r * 0.2f, cy - r * 0.7f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.2f, cy - r * 0.7f), D2D1::Point2F(cx + r * 0.2f, cy + r * 0.7f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.2f, cy + r * 0.7f), D2D1::Point2F(cx - r * 0.35f, cy + r * 0.3f), b, sw);
            if (kind == IconKind::SoundOn) {
                rt_->DrawLine(D2D1::Point2F(cx + r * 0.55f, cy - r * 0.35f), D2D1::Point2F(cx + r * 0.55f, cy + r * 0.35f), b, sw);
                rt_->DrawLine(D2D1::Point2F(cx + r * 0.88f, cy - r * 0.55f), D2D1::Point2F(cx + r * 0.88f, cy + r * 0.55f), b, sw);
            }
            else {
                rt_->DrawLine(D2D1::Point2F(cx + r * 0.45f, cy - r * 0.35f), D2D1::Point2F(cx + r * 0.95f, cy + r * 0.35f), b, sw);
                rt_->DrawLine(D2D1::Point2F(cx + r * 0.95f, cy - r * 0.35f), D2D1::Point2F(cx + r * 0.45f, cy + r * 0.35f), b, sw);
            }
            break;
        }
        case IconKind::Info: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r * 0.85f, r * 0.85f), b, sw);
            rt_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy - r * 0.42f), 1.4f, 1.4f), b);
            rt_->DrawLine(D2D1::Point2F(cx, cy - r * 0.12f), D2D1::Point2F(cx, cy + r * 0.52f), b, sw);
            break;
        }
        case IconKind::Back: {
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.7f, cy), D2D1::Point2F(cx - r * 0.7f, cy), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.7f, cy), D2D1::Point2F(cx - r * 0.1f, cy - r * 0.55f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx - r * 0.7f, cy), D2D1::Point2F(cx - r * 0.1f, cy + r * 0.55f), b, sw);
            break;
        }
        case IconKind::Restart: {
            rt_->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r * 0.72f, r * 0.72f), b, sw);
            rt_->DrawLine(D2D1::Point2F(cx + r * 0.35f, cy - r * 0.7f), D2D1::Point2F(cx + r * 0.8f, cy - r * 0.35f), b, sw);
            break;
        }
        case IconKind::Play: {
            ID2D1PathGeometry* geo = nullptr;
            if (d2dFactory_ && SUCCEEDED(d2dFactory_->CreatePathGeometry(&geo))) {
                ID2D1GeometrySink* sink = nullptr;
                if (SUCCEEDED(geo->Open(&sink))) {
                    sink->BeginFigure(D2D1::Point2F(cx - r * 0.5f, cy - r * 0.75f), D2D1_FIGURE_BEGIN_FILLED);
                    sink->AddLine(D2D1::Point2F(cx + r * 0.8f, cy));
                    sink->AddLine(D2D1::Point2F(cx - r * 0.5f, cy + r * 0.75f));
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->Close();
                    sink->Release();
                }
                rt_->FillGeometry(geo, b);
                geo->Release();
            }
            break;
        }
        }
    }

    void D2DContext::draw_bitmap_cover(ID2D1Bitmap* bmp, const RectF& dest, float opacity) {
        if (!rt_ || !bmp) return;
        D2D1_SIZE_F sz = bmp->GetSize();
        if (sz.width <= 0.0f || sz.height <= 0.0f || dest.w <= 0.0f || dest.h <= 0.0f) return;

        float scale = std::max(dest.w / sz.width, dest.h / sz.height);
        float srcW = dest.w / scale;
        float srcH = dest.h / scale;
        float srcX = (sz.width - srcW) * 0.5f;
        float srcY = (sz.height - srcH) * 0.5f;

        rt_->DrawBitmap(
            bmp,
            dest.d2d(),
            opacity,
            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
            D2D1::RectF(srcX, srcY, srcX + srcW, srcY + srcH));
    }

} // namespace bv::ui
