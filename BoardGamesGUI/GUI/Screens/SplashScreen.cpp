#include "SplashScreen.h"
#include <algorithm>
#include <cmath>

namespace bv::ui {

    namespace {
        float smoothstep01(double t, double t0, double t1) {
            if (t <= t0) return 0.0f;
            if (t >= t1) return 1.0f;
            float u = static_cast<float>((t - t0) / (t1 - t0));
            return u * u * (3.0f - 2.0f * u);
        }
    }

    void SplashScreen::reset() {
        elapsed_ = 0.0;
        finishHold_ = 0.0;
        audioInitDone_ = false;
        skipped_ = false;
        finished_ = false;
        statusLabel_ = L"Preparing your game universe...";
    }

    void SplashScreen::finish_loading_immediately(AssetManager& assets, AudioManager& audio) {
        std::wstring tmp;
        while (!assets.is_loading_complete()) {
            assets.step_load(tmp);
        }
        if (!audioInitDone_) {
            audio.initialize(assets);
            audioInitDone_ = true;
        }
        statusLabel_ = L"Universe ready";
    }

    void SplashScreen::update(double dt, AssetManager& assets, AudioManager& audio) {
        if (finished_) return;
        elapsed_ += dt;

        // Perform one real asset load step per frame so the UI never freezes
        if (!assets.is_loading_complete()) {
            assets.step_load(statusLabel_);
        }
        else if (!audioInitDone_) {
            statusLabel_ = L"Initializing BoardVerse audio...";
            audio.initialize(assets);
            audioInitDone_ = true;
            statusLabel_ = L"Preparing your game universe...";
        }

        bool ready = assets.is_loading_complete() && audioInitDone_;
        if (ready && (elapsed_ >= 2.05 || skipped_)) {
            finishHold_ += dt;
            if (finishHold_ >= 0.35 || skipped_) {
                finished_ = true;
                audio.start_music();
            }
        }
    }

    void SplashScreen::draw(D2DContext& ctx, AssetManager& assets, float viewW, float viewH, float mx, float my) {
        float masterAlpha = 1.0f;
        if (finishHold_ > 0.0 && !skipped_) {
            masterAlpha = 1.0f - smoothstep01(finishHold_, 0.0, 0.35);
        }

        // Deep Navy background
        ctx.rt()->Clear(theme::MainBg);

        // Subtle ambient teal & orange glow circles
        float cx = viewW * 0.5f;
        float cy = viewH * 0.44f;
        float logoAlpha = smoothstep01(elapsed_, 0.05, 0.65) * masterAlpha;
        float titleAlpha = smoothstep01(elapsed_, 0.42, 0.95) * masterAlpha;
        float tagAlpha = smoothstep01(elapsed_, 0.78, 1.28) * masterAlpha;
        float loaderAlpha = smoothstep01(elapsed_, 0.90, 1.35) * masterAlpha;

        ctx.fill_circle(cx - 120.0f, cy - 30.0f, 220.0f, theme::rgba(0x20C9A6, 0.055f * logoAlpha));
        ctx.fill_circle(cx + 130.0f, cy + 40.0f, 190.0f, theme::rgba(0xFFB454, 0.045f * logoAlpha));

        // Centered Logo with subtle pulse ring
        float logoSize = 116.0f;
        float pulse = 1.0f + 0.03f * static_cast<float>(std::sin(elapsed_ * 3.0));
        ctx.draw_circle(cx, cy - 52.0f, 70.0f * pulse, theme::rgba(0x20C9A6, 0.22f * logoAlpha), 2.0f);

        RectF logoRect{ cx - logoSize * 0.5f, cy - 52.0f - logoSize * 0.5f, logoSize, logoSize };
        ID2D1Bitmap* logo = assets.get_bitmap(L"Images\\Logo\\boardverse_logo.png");
        if (logo) {
            ctx.rt()->DrawBitmap(logo, logoRect.d2d(), logoAlpha, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
        else {
            ctx.fill_round_rect(logoRect, 26.0f, theme::rgba(0x1B2940, logoAlpha));
            ctx.draw_round_rect(logoRect, 26.0f, theme::rgba(0x20C9A6, logoAlpha), 3.0f);
        }

        // Welcome Heading
        ctx.draw_text(
            L"Welcome to BoardVerse",
            RectF{ cx - 320.0f, cy + 32.0f, 640.0f, 46.0f },
            FontStyleId::Hero,
            D2D1_COLOR_F{ theme::MainText.r, theme::MainText.g, theme::MainText.b, titleAlpha },
            DWRITE_TEXT_ALIGNMENT_CENTER,
            DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
            false);

        // Tagline
        ctx.draw_text(
            L"12 Games. One Universe.",
            RectF{ cx - 260.0f, cy + 82.0f, 520.0f, 28.0f },
            FontStyleId::Heading,
            D2D1_COLOR_F{ theme::AccentOrange.r, theme::AccentOrange.g, theme::AccentOrange.b, tagAlpha },
            DWRITE_TEXT_ALIGNMENT_CENTER,
            DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
            false);

        // Real Progress Bar + Spinner Dots
        float barW = 320.0f;
        float barH = 6.0f;
        float barY = cy + 138.0f;
        RectF track{ cx - barW * 0.5f, barY, barW, barH };
        ctx.fill_round_rect(track, 3.0f, theme::rgba(0x2B405C, 0.65f * loaderAlpha));

        float realProg = assets.progress();
        if (assets.is_loading_complete() && !audioInitDone_) realProg = 0.94f;
        else if (assets.is_loading_complete() && audioInitDone_) realProg = 1.0f;

        RectF fill{ track.x, track.y, std::max(12.0f, barW * realProg), barH };
        ctx.fill_round_rect(fill, 3.0f, D2D1_COLOR_F{ theme::PrimaryTeal.r, theme::PrimaryTeal.g, theme::PrimaryTeal.b, loaderAlpha });

        // Status label
        ctx.draw_text(
            statusLabel_,
            RectF{ cx - 260.0f, barY + 14.0f, 520.0f, 24.0f },
            FontStyleId::Small,
            D2D1_COLOR_F{ theme::SecondaryText.r, theme::SecondaryText.g, theme::SecondaryText.b, loaderAlpha },
            DWRITE_TEXT_ALIGNMENT_CENTER,
            DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
            false);

        // Subtle Skip Intro button
        skipRect_ = RectF{ viewW - 134.0f, viewH - 56.0f, 108.0f, 34.0f };
        bool hoverSkip = skipRect_.contains(mx, my);
        ctx.draw_button(skipRect_, L"Skip Intro", ButtonVariant::Ghost, hoverSkip, false, 8.0f);
    }

    bool SplashScreen::on_mouse_down(float mx, float my) {
        if (skipRect_.contains(mx, my)) {
            skipped_ = true;
            return true;
        }
        return false;
    }

    bool SplashScreen::on_key_down(WPARAM vk) {
        if (vk == VK_ESCAPE || vk == VK_SPACE || vk == VK_RETURN) {
            skipped_ = true;
            return true;
        }
        return false;
    }

} // namespace bv::ui
