#include "PlayerSetupScreen.h"
#include <algorithm>
#include <cwctype>

namespace bv::ui {

    namespace {
        bool has_non_space(const std::wstring& s) {
            for (wchar_t ch : s) {
                if (!std::iswspace(ch)) return true;
            }
            return false;
        }
    }

    void PlayerSetupScreen::configure_for_game(const GameInfo* game, const UserProfileStore& profile) {
        game_ = game;
        validationError_.clear();

        p1Type_ = bgf::PlayerType::HUMAN;
        p2Type_ = (game && game->supportsSmartAI) ? bgf::PlayerType::AI : bgf::PlayerType::RANDOM;

        std::wstring p1Default = profile.settings().profileName.empty() ? L"Player 1" : profile.settings().profileName;
        p1NameBox_.set_text(p1Default);
        p1NameBox_.set_placeholder(L"Enter Player 1 name...");
        p1NameBox_.set_focused(false);

        p2NameBox_.set_text(L"Player 2");
        p2NameBox_.set_placeholder(L"Enter Player 2 name...");
        p2NameBox_.set_focused(false);

        susP1Sym_ = 'S';
        aiDepth_ = (game && game->supportsDifficultyDepth) ? game->defaultDepth : 4;
    }

    void PlayerSetupScreen::draw(
        D2DContext& ctx,
        AssetManager& assets,
        const RectF& contentBounds,
        float mx,
        float my,
        double timeSec) {

        if (!game_) return;
        typePills_.clear();
        susPills_.clear();
        depthPills_.clear();

        float pad = theme::PagePadding;
        float x = contentBounds.x + pad;
        float y = contentBounds.y + 18.0f;
        float w = contentBounds.w - pad * 2.0f;

        // Top Bar
        backRect_ = RectF{ x, y, 128.0f, 36.0f };
        ctx.draw_button(backRect_, L"<- Back", ButtonVariant::Secondary, backRect_.contains(mx, my), false, 9.0f);

        infoRect_ = RectF{ x + w - 146.0f, y, 146.0f, 36.0f };
        ctx.draw_button(infoRect_, L"Game Rules", ButtonVariant::Secondary, infoRect_.contains(mx, my), false, 9.0f);

        y += 54.0f;

        // Game Hero Summary Card
        float heroH = 152.0f;
        RectF hero{ x, y, w, heroH };
        ctx.fill_round_rect(hero, 14.0f, theme::SecondaryBg);
        ctx.draw_round_rect(hero, 14.0f, theme::Border, 1.2f);

        RectF art{ hero.x + 16.0f, hero.y + 16.0f, 220.0f, heroH - 32.0f };
        if (ID2D1Bitmap* bmp = assets.get_bitmap(game_->imageAssetRelPath)) {
            ctx.rt()->PushAxisAlignedClip(art.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            ctx.draw_bitmap_cover(bmp, art, 1.0f);
            ctx.rt()->PopAxisAlignedClip();
        }
        else {
            ctx.fill_round_rect(art, 10.0f, theme::CardBg);
        }
        ctx.draw_round_rect(art, 10.0f, theme::Border, 1.0f);

        float tx = art.x + art.w + 22.0f;
        float tw = w - (tx - hero.x) - 20.0f;
        ctx.draw_text(game_->title, RectF{ tx, hero.y + 18.0f, tw, 34.0f },
            FontStyleId::Title, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        float bw = 0.0f;
        ctx.draw_badge(tx, hero.y + 58.0f, game_->categoryLabel, theme::rgba(0x20C9A6, 0.18f), theme::BrightTeal, &bw);
        if (game_->supportsSmartAI) {
            ctx.draw_badge(tx + bw + 8.0f, hero.y + 58.0f, L"SMART AI SUPPORTED", theme::rgba(0xFFB454, 0.18f), theme::AccentOrange);
        }
        else {
            ctx.draw_badge(tx + bw + 8.0f, hero.y + 58.0f, L"HUMAN & RANDOM BOT", theme::rgba(0xA8B4C8, 0.16f), theme::SecondaryText);
        }

        ctx.draw_text(game_->shortDescription, RectF{ tx, hero.y + 92.0f, tw, 44.0f },
            FontStyleId::Body, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);

        y += heroH + 22.0f;

        // Two Player Slot Cards
        float gap = 20.0f;
        float slotW = (w - gap) * 0.5f;
        float slotH = 210.0f;

        auto draw_slot = [&](int idx, float sx, bgf::PlayerType selType, TextInputBox& nameBox) {
            RectF card{ sx, y, slotW, slotH };
            ctx.fill_round_rect(card, 14.0f, theme::CardBg);
            ctx.draw_round_rect(card, 14.0f, idx == 0 ? theme::rgba(0x20C9A6, 0.55f) : theme::rgba(0xFFB454, 0.55f), 1.2f);

            std::wstring slotTitle = (idx == 0) ? L"Player 1" : L"Player 2";
            std::wstring symTag = L"";
            if (game_->id == GameId::SUS) {
                char s = (idx == 0) ? susP1Sym_ : ((susP1Sym_ == 'S') ? 'U' : 'S');
                symTag = std::wstring(L"Symbol: ") + static_cast<wchar_t>(s);
            }
            else if (game_->id == GameId::NumericalXO) {
                symTag = (idx == 0) ? L"Odd: 1,3,5,7,9" : L"Even: 2,4,6,8";
            }
            else if (game_->id == GameId::WordXO) {
                symTag = L"Letters A-Z";
            }
            else {
                symTag = (idx == 0) ? L"Mark: X" : L"Mark: O";
            }

            ctx.draw_text(slotTitle, RectF{ sx + 20.0f, y + 16.0f, 150.0f, 26.0f }, FontStyleId::Heading, theme::MainText);
            ctx.draw_badge(sx + slotW - 140.0f, y + 18.0f, symTag,
                idx == 0 ? theme::rgba(0x20C9A6, 0.18f) : theme::rgba(0xFFB454, 0.18f),
                idx == 0 ? theme::BrightTeal : theme::AccentOrange);

            ctx.draw_text(L"PLAYER TYPE", RectF{ sx + 20.0f, y + 54.0f, slotW - 40.0f, 18.0f },
                FontStyleId::Badge, theme::SecondaryText);

            struct Opt { bgf::PlayerType t; std::wstring lbl; };
            std::vector<Opt> opts = {
                { bgf::PlayerType::HUMAN,  L"Human" },
                { bgf::PlayerType::RANDOM, L"Random Computer" }
            };
            if (game_->supportsSmartAI) {
                opts.push_back({ bgf::PlayerType::AI, L"Smart AI" });
            }

            float px = sx + 20.0f;
            float py = y + 76.0f;
            float pillGap = 8.0f;
            float pillW = (slotW - 40.0f - pillGap * (opts.size() - 1)) / static_cast<float>(opts.size());
            for (const auto& o : opts) {
                RectF pr{ px, py, pillW, 34.0f };
                typePills_.push_back({ idx, o.t, o.lbl, pr });
                bool active = (selType == o.t);
                bool hov = pr.contains(mx, my);
                ctx.fill_round_rect(pr, 9.0f, active ? theme::PrimaryTeal : (hov ? theme::CardHoverBg : theme::SecondaryBg));
                ctx.draw_round_rect(pr, 9.0f, active ? theme::PrimaryTeal : theme::Border, 1.0f);
                ctx.draw_text(o.lbl, pr, FontStyleId::Small, active ? theme::rgba(0x0B1320) : theme::MainText,
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
                px += pillW + pillGap;
            }

            // Dynamic Name Field
            if (selType == bgf::PlayerType::HUMAN) {
                ctx.draw_text(L"PLAYER NAME", RectF{ sx + 20.0f, y + 124.0f, slotW - 40.0f, 18.0f },
                    FontStyleId::Badge, theme::SecondaryText);
                nameBox.set_bounds(RectF{ sx + 20.0f, y + 146.0f, slotW - 40.0f, 40.0f });
                nameBox.draw(ctx, timeSec, false);
            }
            else if (selType == bgf::PlayerType::RANDOM) {
                RectF autoBox{ sx + 20.0f, y + 134.0f, slotW - 40.0f, 52.0f };
                ctx.fill_round_rect(autoBox, 10.0f, theme::SecondaryBg);
                ctx.draw_round_rect(autoBox, 10.0f, theme::Border, 1.0f);
                ctx.draw_text(L"Automated Opponent: Random Bot\nSelects randomly from valid moves.",
                    RectF{ autoBox.x + 14.0f, autoBox.y + 6.0f, autoBox.w - 28.0f, autoBox.h - 12.0f },
                    FontStyleId::Small, theme::SecondaryText);
            }
            else {
                RectF autoBox{ sx + 20.0f, y + 134.0f, slotW - 40.0f, 52.0f };
                ctx.fill_round_rect(autoBox, 10.0f, theme::rgba(0x20C9A6, 0.08f));
                ctx.draw_round_rect(autoBox, 10.0f, theme::rgba(0x20C9A6, 0.40f), 1.0f);
                ctx.draw_text(L"Automated Opponent: Smart AI\nUses game-specific search / Minimax.",
                    RectF{ autoBox.x + 14.0f, autoBox.y + 6.0f, autoBox.w - 28.0f, autoBox.h - 12.0f },
                    FontStyleId::Small, theme::BrightTeal);
            }
        };

        draw_slot(0, x, p1Type_, p1NameBox_);
        draw_slot(1, x + slotW + gap, p2Type_, p2NameBox_);

        y += slotH + 18.0f;

        // Genuine Game-Specific Settings Strip (SUS symbol choice OR 4x4 AI depth)
        if (game_->supportsSymbolChoice) {
            RectF optBar{ x, y, w, 58.0f };
            ctx.fill_round_rect(optBar, 12.0f, theme::SecondaryBg);
            ctx.draw_round_rect(optBar, 12.0f, theme::Border, 1.0f);
            ctx.draw_text(L"Player 1 Letter Choice (SUS):", RectF{ x + 20.0f, y, 250.0f, 58.0f },
                FontStyleId::BodyBold, theme::MainText);

            RectF pS{ x + 270.0f, y + 12.0f, 120.0f, 34.0f };
            RectF pU{ x + 402.0f, y + 12.0f, 120.0f, 34.0f };
            susPills_.push_back({ 'S', L"Use 'S'", pS });
            susPills_.push_back({ 'U', L"Use 'U'", pU });
            for (const auto& sp : susPills_) {
                bool act = (susP1Sym_ == sp.value);
                ctx.fill_round_rect(sp.rect, 8.0f, act ? theme::PrimaryTeal : theme::CardBg);
                ctx.draw_round_rect(sp.rect, 8.0f, act ? theme::PrimaryTeal : theme::Border, 1.0f);
                ctx.draw_text(sp.label, sp.rect, FontStyleId::BodyBold, act ? theme::rgba(0x0B1320) : theme::MainText,
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            }
            y += 74.0f;
        }
        else if (game_->supportsDifficultyDepth &&
                 (p1Type_ == bgf::PlayerType::AI || p2Type_ == bgf::PlayerType::AI)) {
            RectF optBar{ x, y, w, 58.0f };
            ctx.fill_round_rect(optBar, 12.0f, theme::SecondaryBg);
            ctx.draw_round_rect(optBar, 12.0f, theme::Border, 1.0f);
            ctx.draw_text(L"Smart AI Search Depth (4x4 Minimax):", RectF{ x + 20.0f, y, 290.0f, 58.0f },
                FontStyleId::BodyBold, theme::MainText);

            struct DOpt { int d; std::wstring lbl; };
            std::vector<DOpt> dOpts = { { 2, L"Depth 2 (Fast)" }, { 4, L"Depth 4 (Standard)" }, { 6, L"Depth 6 (Deep)" } };
            float dx = x + 318.0f;
            for (const auto& d : dOpts) {
                RectF r{ dx, y + 12.0f, 145.0f, 34.0f };
                depthPills_.push_back({ d.d, d.lbl, r });
                bool act = (aiDepth_ == d.d);
                ctx.fill_round_rect(r, 8.0f, act ? theme::PrimaryTeal : theme::CardBg);
                ctx.draw_round_rect(r, 8.0f, act ? theme::PrimaryTeal : theme::Border, 1.0f);
                ctx.draw_text(d.lbl, r, FontStyleId::Small, act ? theme::rgba(0x0B1320) : theme::MainText,
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
                dx += 155.0f;
            }
            y += 74.0f;
        }

        if (!validationError_.empty()) {
            ctx.draw_text(validationError_, RectF{ x, y, w - 230.0f, 28.0f },
                FontStyleId::BodyBold, theme::DangerRed);
        }

        startRect_ = RectF{ x + w - 210.0f, std::min(contentBounds.y + contentBounds.h - 72.0f, y + 8.0f), 210.0f, 46.0f };
        ctx.draw_button(startRect_, L"Start Match", ButtonVariant::PrimaryTeal, startRect_.contains(mx, my), false, 11.0f);
    }

    SetupEvents PlayerSetupScreen::on_mouse_down(float mx, float my, AudioManager& audio) {
        SetupEvents ev;
        if (!game_) return ev;

        if (p1Type_ == bgf::PlayerType::HUMAN) p1NameBox_.on_mouse_down(mx, my);
        else p1NameBox_.set_focused(false);

        if (p2Type_ == bgf::PlayerType::HUMAN) p2NameBox_.on_mouse_down(mx, my);
        else p2NameBox_.set_focused(false);

        if (backRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Navigate);
            ev.goBack = true;
            return ev;
        }
        if (infoRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Click);
            ev.showInstructions = true;
            return ev;
        }

        for (const auto& p : typePills_) {
            if (p.rect.contains(mx, my)) {
                if (p.slot == 0) p1Type_ = p.type;
                else p2Type_ = p.type;
                validationError_.clear();
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        for (const auto& sp : susPills_) {
            if (sp.rect.contains(mx, my)) {
                susP1Sym_ = static_cast<char>(sp.value);
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        for (const auto& dp : depthPills_) {
            if (dp.rect.contains(mx, my)) {
                aiDepth_ = dp.value;
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        if (startRect_.contains(mx, my)) {
            if (p1Type_ == bgf::PlayerType::HUMAN && !has_non_space(p1NameBox_.text())) {
                validationError_ = L"Please enter a valid name for Player 1.";
                audio.play_sfx(SfxId::InvalidMove);
                return ev;
            }
            if (p2Type_ == bgf::PlayerType::HUMAN && !has_non_space(p2NameBox_.text())) {
                validationError_ = L"Please enter a valid name for Player 2.";
                audio.play_sfx(SfxId::InvalidMove);
                return ev;
            }

            ev.config.gameId = game_->id;
            ev.config.player1Type = p1Type_;
            ev.config.player2Type = p2Type_;
            ev.config.susPlayer1Symbol = susP1Sym_;
            ev.config.aiDepth = aiDepth_;

            if (p1Type_ == bgf::PlayerType::HUMAN) ev.config.player1Name = p1NameBox_.utf8_text();
            else if (p1Type_ == bgf::PlayerType::RANDOM) ev.config.player1Name = "Random Bot 1";
            else ev.config.player1Name = "Smart AI 1";

            if (p2Type_ == bgf::PlayerType::HUMAN) ev.config.player2Name = p2NameBox_.utf8_text();
            else if (p2Type_ == bgf::PlayerType::RANDOM) ev.config.player2Name = (p1Type_ == bgf::PlayerType::RANDOM) ? "Random Bot 2" : "Random Bot";
            else ev.config.player2Name = (p1Type_ == bgf::PlayerType::AI) ? "Smart AI 2" : "BoardVerse AI";

            ev.startMatch = true;
            return ev;
        }

        return ev;
    }

    bool PlayerSetupScreen::on_char(wchar_t ch) {
        if (p1Type_ == bgf::PlayerType::HUMAN && p1NameBox_.on_char(ch)) {
            validationError_.clear();
            return true;
        }
        if (p2Type_ == bgf::PlayerType::HUMAN && p2NameBox_.on_char(ch)) {
            validationError_.clear();
            return true;
        }
        return false;
    }

    bool PlayerSetupScreen::on_key_down(WPARAM vk) {
        return p1NameBox_.on_key_down(vk) || p2NameBox_.on_key_down(vk);
    }

} // namespace bv::ui
