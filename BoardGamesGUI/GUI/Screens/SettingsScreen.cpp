#include "SettingsScreen.h"
#include <algorithm>
#include <cmath>

namespace bv::ui {

    void SettingsScreen::sync_from_store(const UserProfileStore& store) {
        profileNameBox_.set_text(store.settings().profileName);
        profileNameBox_.set_placeholder(L"Enter your profile name...");
        profileNameBox_.set_max_len(22);
    }

    void SettingsScreen::draw(
        D2DContext& ctx,
        const UserProfileStore& store,
        const AudioManager& audio,
        const RectF& contentBounds,
        float mx,
        float my,
        double timeSec) {

        float pad = theme::PagePadding;
        float x = contentBounds.x + pad;
        float y = contentBounds.y + 20.0f;
        float w = contentBounds.w - pad * 2.0f;

        ctx.draw_text(L"Settings", RectF{ x, y, 300.0f, 34.0f }, FontStyleId::Title, theme::MainText);
        ctx.draw_text(L"Configure audio, profile, and desktop window preferences.", RectF{ x, y + 34.0f, 480.0f, 22.0f },
            FontStyleId::Body, theme::SecondaryText);

        y += 74.0f;

        float colGap = 22.0f;
        float leftW = (w - colGap) * 0.56f;
        float rightW = w - colGap - leftW;

        // Left Column: Audio & Profile
        RectF audioCard{ x, y, leftW, 290.0f };
        ctx.fill_round_rect(audioCard, 14.0f, theme::CardBg);
        ctx.draw_round_rect(audioCard, 14.0f, theme::Border, 1.1f);

        float ax = audioCard.x + 24.0f;
        float ay = audioCard.y + 20.0f;
        float aw = leftW - 48.0f;
        ctx.draw_text(L"AUDIO CONTROLS", RectF{ ax, ay, aw, 20.0f }, FontStyleId::Badge, theme::PrimaryTeal);

        // Background Music Row
        ay += 32.0f;
        ctx.draw_text(L"Background Music", RectF{ ax, ay, 220.0f, 28.0f }, FontStyleId::Heading, theme::MainText);
        musicToggleRect_ = RectF{ ax + aw - 88.0f, ay - 2.0f, 88.0f, 32.0f };
        ctx.draw_button(musicToggleRect_, audio.music_enabled() ? L"ON" : L"OFF",
            audio.music_enabled() ? ButtonVariant::PrimaryTeal : ButtonVariant::Secondary,
            musicToggleRect_.contains(mx, my), false, 8.0f);

        ay += 42.0f;
        int mPct = static_cast<int>(std::round(audio.music_volume() * 100.0f));
        ctx.draw_text(L"Music Volume: " + std::to_wstring(mPct) + L"%", RectF{ ax, ay, 170.0f, 24.0f },
            FontStyleId::Body, theme::SecondaryText);
        musicSliderRect_ = RectF{ ax + 180.0f, ay + 4.0f, aw - 180.0f, 16.0f };
        ctx.fill_round_rect(RectF{ musicSliderRect_.x, musicSliderRect_.y + 4.0f, musicSliderRect_.w, 8.0f }, 4.0f, theme::SecondaryBg);
        ctx.fill_round_rect(RectF{ musicSliderRect_.x, musicSliderRect_.y + 4.0f, musicSliderRect_.w * audio.music_volume(), 8.0f },
            4.0f, theme::PrimaryTeal);
        ctx.fill_circle(musicSliderRect_.x + musicSliderRect_.w * audio.music_volume(), musicSliderRect_.y + 8.0f, 9.0f, theme::BrightTeal);

        // SFX Row
        ay += 52.0f;
        ctx.draw_text(L"Sound Effects (SFX)", RectF{ ax, ay, 220.0f, 28.0f }, FontStyleId::Heading, theme::MainText);
        sfxToggleRect_ = RectF{ ax + aw - 88.0f, ay - 2.0f, 88.0f, 32.0f };
        ctx.draw_button(sfxToggleRect_, audio.sfx_enabled() ? L"ON" : L"OFF",
            audio.sfx_enabled() ? ButtonVariant::PrimaryTeal : ButtonVariant::Secondary,
            sfxToggleRect_.contains(mx, my), false, 8.0f);

        ay += 42.0f;
        int sPct = static_cast<int>(std::round(audio.sfx_volume() * 100.0f));
        ctx.draw_text(L"SFX Volume: " + std::to_wstring(sPct) + L"%", RectF{ ax, ay, 170.0f, 24.0f },
            FontStyleId::Body, theme::SecondaryText);
        sfxSliderRect_ = RectF{ ax + 180.0f, ay + 4.0f, aw - 180.0f, 16.0f };
        ctx.fill_round_rect(RectF{ sfxSliderRect_.x, sfxSliderRect_.y + 4.0f, sfxSliderRect_.w, 8.0f }, 4.0f, theme::SecondaryBg);
        ctx.fill_round_rect(RectF{ sfxSliderRect_.x, sfxSliderRect_.y + 4.0f, sfxSliderRect_.w * audio.sfx_volume(), 8.0f },
            4.0f, theme::AccentOrange);
        ctx.fill_circle(sfxSliderRect_.x + sfxSliderRect_.w * audio.sfx_volume(), sfxSliderRect_.y + 8.0f, 9.0f, theme::AccentOrange);

        // Profile & Window Card below Audio
        RectF prefCard{ x, y + 308.0f, leftW, 180.0f };
        ctx.fill_round_rect(prefCard, 14.0f, theme::CardBg);
        ctx.draw_round_rect(prefCard, 14.0f, theme::Border, 1.1f);

        float px = prefCard.x + 24.0f;
        float py = prefCard.y + 20.0f;
        ctx.draw_text(L"PLAYER PROFILE & WINDOW", RectF{ px, py, aw, 20.0f }, FontStyleId::Badge, theme::PrimaryTeal);

        py += 30.0f;
        ctx.draw_text(L"Player Name", RectF{ px, py, 140.0f, 38.0f }, FontStyleId::BodyBold, theme::MainText);
        profileNameBox_.set_bounds(RectF{ px + 148.0f, py, aw - 148.0f, 38.0f });
        profileNameBox_.draw(ctx, timeSec, false);

        py += 58.0f;
        ctx.draw_text(L"Start Window Maximized", RectF{ px, py, 240.0f, 34.0f }, FontStyleId::BodyBold, theme::MainText);
        maxToggleRect_ = RectF{ px + aw - 88.0f, py, 88.0f, 32.0f };
        bool startMax = store.settings().startMaximized;
        ctx.draw_button(maxToggleRect_, startMax ? L"YES" : L"NO",
            startMax ? ButtonVariant::PrimaryTeal : ButtonVariant::Secondary,
            maxToggleRect_.contains(mx, my), false, 8.0f);

        // Right Column: Theme + About BoardVerse
        float rx = x + leftW + colGap;
        RectF themeCard{ rx, y, rightW, 210.0f };
        ctx.fill_round_rect(themeCard, 14.0f, theme::CardBg);
        ctx.draw_round_rect(themeCard, 14.0f, theme::Border, 1.1f);

        float tx = themeCard.x + 24.0f;
        float ty = themeCard.y + 20.0f;
        float tw = rightW - 48.0f;
        ctx.draw_text(L"VISUAL IDENTITY", RectF{ tx, ty, tw, 20.0f }, FontStyleId::Badge, theme::PrimaryTeal);
        ctx.draw_text(L"BoardVerse Dark Gaming", RectF{ tx, ty + 26.0f, tw, 28.0f }, FontStyleId::Heading, theme::MainText);
        ctx.draw_text(L"Engineered with Direct2D, DirectWrite & XAudio2.", RectF{ tx, ty + 56.0f, tw, 24.0f },
            FontStyleId::Small, theme::SecondaryText);

        struct Swatch { D2D1_COLOR_F col; std::wstring name; };
        Swatch swatches[4] = {
            { theme::MainBg,       L"#101827" },
            { theme::CardBg,       L"#1B2940" },
            { theme::PrimaryTeal,  L"#20C9A6" },
            { theme::AccentOrange, L"#FFB454" }
        };
        float swW = (tw - 24.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            RectF sr{ tx + i * (swW + 8.0f), ty + 96.0f, swW, 56.0f };
            ctx.fill_round_rect(sr, 10.0f, swatches[i].col);
            ctx.draw_round_rect(sr, 10.0f, theme::Border, 1.0f);
            ctx.draw_text(swatches[i].name, RectF{ sr.x, sr.y + 62.0f, sr.w, 18.0f },
                FontStyleId::Small, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        }

        RectF aboutCard{ rx, y + 228.0f, rightW, 260.0f };
        ctx.fill_round_rect(aboutCard, 14.0f, theme::CardBg);
        ctx.draw_round_rect(aboutCard, 14.0f, theme::Border, 1.1f);

        float abx = aboutCard.x + 24.0f;
        float aby = aboutCard.y + 20.0f;
        ctx.draw_text(L"ABOUT BOARDVERSE", RectF{ abx, aby, tw, 20.0f }, FontStyleId::Badge, theme::AccentOrange);
        ctx.draw_text(L"BoardVerse Launcher v1.0", RectF{ abx, aby + 28.0f, tw, 28.0f }, FontStyleId::Heading, theme::MainText);
        ctx.draw_text(
            L"Tagline: 12 Games. One Universe.\n\n"
            L"Powered by the C++ BoardGame_Framework (Board<T>, Player<T>, GameEngine<T>) running all 8 Individual, 3 Group, and 1 Classic board game natively on Windows.",
            RectF{ abx, aby + 64.0f, tw, 150.0f },
            FontStyleId::Body, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    }

    void SettingsScreen::update_slider_from_x(float mx, UserProfileStore& store, AudioManager& audio) {
        if (dragging_ == DragSlider::Music && musicSliderRect_.w > 1.0f) {
            float v = std::clamp((mx - musicSliderRect_.x) / musicSliderRect_.w, 0.0f, 1.0f);
            audio.set_music_volume(v);
            store.settings().musicVolume = v;
        }
        else if (dragging_ == DragSlider::Sfx && sfxSliderRect_.w > 1.0f) {
            float v = std::clamp((mx - sfxSliderRect_.x) / sfxSliderRect_.w, 0.0f, 1.0f);
            audio.set_sfx_volume(v);
            store.settings().sfxVolume = v;
        }
    }

    void SettingsScreen::on_mouse_down(float mx, float my, UserProfileStore& store, AudioManager& audio) {
        profileNameBox_.on_mouse_down(mx, my);

        if (musicToggleRect_.contains(mx, my)) {
            bool next = !audio.music_enabled();
            audio.set_music_enabled(next);
            store.settings().musicEnabled = next;
            store.save();
            audio.play_sfx(SfxId::Click);
            return;
        }
        if (sfxToggleRect_.contains(mx, my)) {
            bool next = !audio.sfx_enabled();
            audio.set_sfx_enabled(next);
            store.settings().sfxEnabled = next;
            store.save();
            if (next) audio.play_sfx(SfxId::Click);
            return;
        }
        if (maxToggleRect_.contains(mx, my)) {
            store.settings().startMaximized = !store.settings().startMaximized;
            store.save();
            audio.play_sfx(SfxId::Click);
            return;
        }

        RectF musicHit{ musicSliderRect_.x - 10.0f, musicSliderRect_.y - 10.0f, musicSliderRect_.w + 20.0f, 36.0f };
        RectF sfxHit{ sfxSliderRect_.x - 10.0f, sfxSliderRect_.y - 10.0f, sfxSliderRect_.w + 20.0f, 36.0f };
        if (musicHit.contains(mx, my)) {
            dragging_ = DragSlider::Music;
            update_slider_from_x(mx, store, audio);
        }
        else if (sfxHit.contains(mx, my)) {
            dragging_ = DragSlider::Sfx;
            update_slider_from_x(mx, store, audio);
        }
    }

    void SettingsScreen::on_mouse_move(float mx, float /*my*/, bool leftDown, UserProfileStore& store, AudioManager& audio) {
        if (leftDown && dragging_ != DragSlider::None) {
            update_slider_from_x(mx, store, audio);
        }
    }

    void SettingsScreen::on_mouse_up(UserProfileStore& store, AudioManager& audio) {
        if (dragging_ != DragSlider::None) {
            if (dragging_ == DragSlider::Sfx) audio.play_sfx(SfxId::Click);
            dragging_ = DragSlider::None;
            store.save();
        }
    }

    bool SettingsScreen::on_char(wchar_t ch, UserProfileStore& store) {
        if (profileNameBox_.on_char(ch)) {
            if (!profileNameBox_.text().empty()) {
                store.settings().profileName = profileNameBox_.text();
                store.save();
            }
            return true;
        }
        return false;
    }

    bool SettingsScreen::on_key_down(WPARAM vk, UserProfileStore& store) {
        bool handled = profileNameBox_.on_key_down(vk);
        if (handled && !profileNameBox_.text().empty()) {
            store.settings().profileName = profileNameBox_.text();
            store.save();
        }
        return handled;
    }

} // namespace bv::ui
