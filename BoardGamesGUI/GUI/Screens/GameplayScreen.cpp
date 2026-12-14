#include "GameplayScreen.h"
#include <algorithm>
#include <cwctype>

namespace bv::ui {

    namespace {
        std::wstring utf8_to_wide(const std::string& s) {
            if (s.empty()) return {};
            int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
            std::wstring w(len, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), len);
            return w;
        }

        std::wstring player_type_label(bgf::PlayerType t) {
            switch (t) {
            case bgf::PlayerType::RANDOM: return L"Random Bot";
            case bgf::PlayerType::AI:     return L"Smart AI";
            default:                      return L"Human";
            }
        }
    }

    void GameplayScreen::on_match_started(const GameInfo* /*info*/) {
        selectedLetter_ = 'A';
        selectedNumber_ = 1;
        selectedFromR_ = -1;
        selectedFromC_ = -1;
        endDelayTimer_ = 0.0;
        resultTriggered_ = false;
    }

    void GameplayScreen::update(double dt, const GameController& controller, bool& outOpenResult) {
        outOpenResult = false;
        const IGameSession* sess = controller.session();
        if (!sess) return;

        if (sess->status() != bgf::GameStatus::IN_PROGRESS && !resultTriggered_) {
            endDelayTimer_ += dt;
            if (endDelayTimer_ >= 0.60) {
                resultTriggered_ = true;
                outOpenResult = true;
            }
        }
        else if (sess->status() == bgf::GameStatus::IN_PROGRESS) {
            endDelayTimer_ = 0.0;
            resultTriggered_ = false;
        }
    }

    void GameplayScreen::draw_player_panel(
        D2DContext& ctx,
        const GameInfo& info,
        const IGameSession& session,
        int idx,
        const RectF& rect,
        bool activeTurn,
        int scoreVal) {

        D2D1_COLOR_F accent = (idx == 0) ? theme::PrimaryTeal : theme::AccentOrange;
        ctx.fill_round_rect(rect, 14.0f, activeTurn ? theme::CardHoverBg : theme::CardBg);
        ctx.draw_round_rect(rect, 14.0f, activeTurn ? accent : theme::Border, activeTurn ? 2.0f : 1.0f);

        float x = rect.x + 16.0f;
        float y = rect.y + 14.0f;
        float w = rect.w - 32.0f;

        std::wstring slotLbl = (idx == 0) ? L"PLAYER 1" : L"PLAYER 2";
        ctx.draw_text(slotLbl, RectF{ x, y, 90.0f, 18.0f }, FontStyleId::Badge, accent);

        if (activeTurn && session.status() == bgf::GameStatus::IN_PROGRESS) {
            ctx.draw_badge(rect.x + rect.w - 102.0f, y - 2.0f, L"ACTIVE TURN",
                theme::rgba(0x20C9A6, 0.22f), theme::BrightTeal);
        }

        y += 22.0f;
        ctx.draw_text(utf8_to_wide(session.player_name(idx)), RectF{ x, y, w, 26.0f },
            FontStyleId::Heading, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        y += 30.0f;
        std::wstring sym = utf8_to_wide(session.player_symbol_label(idx));
        std::wstring typeLbl = player_type_label(session.player_type(idx));
        float bw = 0.0f;
        ctx.draw_badge(x, y, typeLbl, theme::SecondaryBg, theme::SecondaryText, &bw);
        ctx.draw_badge(x + bw + 8.0f, y, L"Symbol: " + sym,
            idx == 0 ? theme::rgba(0x20C9A6, 0.16f) : theme::rgba(0xFFB454, 0.16f), accent);

        if (scoreVal >= 0) {
            y += 32.0f;
            std::wstring scoreName = (info.id == GameId::SUS) ? L"S-U-S Score: " : L"3-in-a-Row: ";
            ctx.draw_text(scoreName + std::to_wstring(scoreVal), RectF{ x, y, w, 22.0f },
                FontStyleId::BodyBold, theme::MainText);
        }
    }

    void GameplayScreen::draw(
        D2DContext& ctx,
        const GameInfo& info,
        const GameController& controller,
        const AudioManager& audio,
        const RectF& contentBounds,
        float mx,
        float my,
        double /*timeSec*/) {

        const IGameSession* sess = controller.session();
        if (!sess) return;

        letterBtns_.clear();
        numberBtns_.clear();

        float pad = theme::PagePadding;
        float x = contentBounds.x + pad;
        float y = contentBounds.y + 14.0f;
        float w = contentBounds.w - pad * 2.0f;

        // Top Control Bar
        backRect_ = RectF{ x, y, 146.0f, 36.0f };
        ctx.draw_button(backRect_, L"<- Back to Games", ButtonVariant::Secondary, backRect_.contains(mx, my), false, 9.0f);

        ctx.draw_text(info.title, RectF{ x + 162.0f, y, w - 530.0f, 36.0f },
            FontStyleId::Title, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        float rx = x + w;
        sfxBtnRect_ = RectF{ rx - 40.0f, y, 40.0f, 36.0f };
        musicBtnRect_ = RectF{ rx - 88.0f, y, 40.0f, 36.0f };
        restartRect_ = RectF{ rx - 202.0f, y, 104.0f, 36.0f };
        infoRect_ = RectF{ rx - 320.0f, y, 108.0f, 36.0f };

        ctx.draw_button(infoRect_, L"Rules", ButtonVariant::Secondary, infoRect_.contains(mx, my), false, 9.0f);
        ctx.draw_button(restartRect_, L"Restart", ButtonVariant::AccentOrange, restartRect_.contains(mx, my), false, 9.0f);

        auto draw_audio_icon_btn = [&](const RectF& r, bool on, const wchar_t* tag) {
            bool hov = r.contains(mx, my);
            ctx.fill_round_rect(r, 9.0f, hov ? theme::CardHoverBg : theme::SecondaryBg);
            ctx.draw_round_rect(r, 9.0f, on ? theme::PrimaryTeal : theme::Border, 1.1f);
            ctx.draw_text(tag, r, FontStyleId::Badge, on ? theme::BrightTeal : theme::SecondaryText,
                DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        };
        draw_audio_icon_btn(musicBtnRect_, audio.music_enabled(), L"BGM");
        draw_audio_icon_btn(sfxBtnRect_, audio.sfx_enabled(), L"SFX");

        y += 50.0f;

        // Left HUD column (Player cards + Status) + Right/Center Board column
        float hudW = std::clamp(w * 0.28f, 250.0f, 320.0f);
        float boardX = x + hudW + 24.0f;
        float boardW = w - hudW - 24.0f;
        float bodyH = contentBounds.h - (y - contentBounds.y) - 18.0f;

        auto scores = sess->live_scores();
        int turn = sess->current_turn();
        bool inProg = (sess->status() == bgf::GameStatus::IN_PROGRESS);

        float cardH = (scores.first >= 0) ? 136.0f : 112.0f;
        draw_player_panel(ctx, info, *sess, 0, RectF{ x, y, hudW, cardH }, inProg && turn == 0, scores.first);
        draw_player_panel(ctx, info, *sess, 1, RectF{ x, y + cardH + 14.0f, hudW, cardH }, inProg && turn == 1, scores.second);

        // Status Card
        float stY = y + (cardH + 14.0f) * 2.0f;
        RectF statusBox{ x, stY, hudW, std::max(120.0f, bodyH - (stY - y)) };
        ctx.fill_round_rect(statusBox, 14.0f, theme::SecondaryBg);
        ctx.draw_round_rect(statusBox, 14.0f, theme::Border, 1.0f);

        ctx.draw_text(L"MATCH STATUS", RectF{ x + 16.0f, stY + 14.0f, hudW - 32.0f, 18.0f },
            FontStyleId::Badge, theme::PrimaryTeal);

        std::wstring statusText;
        D2D1_COLOR_F statusCol = theme::MainText;
        if (!inProg) {
            statusText = utf8_to_wide(sess->status_message());
            statusCol = (sess->status() == bgf::GameStatus::DRAW) ? theme::SecondaryText : theme::AccentOrange;
        }
        else if (controller.is_ai_thinking()) {
            statusText = utf8_to_wide(sess->player_name(turn)) + L" is thinking...";
            statusCol = theme::BrightTeal;
        }
        else {
            statusText = utf8_to_wide(sess->player_name(turn)) + L"'s Turn";
            statusCol = (turn == 0) ? theme::BrightTeal : theme::AccentOrange;
        }

        ctx.draw_text(statusText, RectF{ x + 16.0f, stY + 38.0f, hudW - 32.0f, 34.0f },
            FontStyleId::Heading, statusCol);

        ctx.draw_text(L"Moves played: " + std::to_wstring(sess->move_count()),
            RectF{ x + 16.0f, stY + 76.0f, hudW - 32.0f, 22.0f },
            FontStyleId::Small, theme::SecondaryText);

        std::wstring hintText = L"";
        if (info.id == GameId::FourByFourXO) {
            hintText = (selectedFromR_ >= 0)
                ? L"Click a highlighted adjacent square to slide your piece."
                : L"Click one of your tokens to see valid adjacent moves.";
        }
        else if (info.id == GameId::WordXO) {
            hintText = L"Pick a letter (A-Z) below or type a key, then click an empty cell.";
        }
        else if (info.id == GameId::NumericalXO) {
            hintText = L"Pick an available number below or press 1-9, then click a cell.";
        }
        else if (info.id == GameId::InfinityXO) {
            hintText = L"After 6 moves, the oldest mark vanishes after every turn.";
        }
        else if (info.id == GameId::MemoryXO) {
            hintText = L"Marks stay hidden until the match ends. Avoid occupied cells!";
        }
        else if (info.id == GameId::MisereXO) {
            hintText = L"Inverse rules: completing 3 in a row loses!";
        }

        if (!hintText.empty()) {
            ctx.draw_text(hintText, RectF{ x + 16.0f, stY + 104.0f, hudW - 32.0f, 52.0f },
                FontStyleId::Small, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
        }

        if (!controller.feedback_banner().empty()) {
            RectF toast{ x + 12.0f, statusBox.y + statusBox.h - 46.0f, hudW - 24.0f, 34.0f };
            ctx.fill_round_rect(toast, 8.0f, theme::rgba(0xFF5E7A, 0.18f));
            ctx.draw_round_rect(toast, 8.0f, theme::DangerRed, 1.0f);
            ctx.draw_text(controller.feedback_banner(), RectF{ toast.x + 10.0f, toast.y, toast.w - 20.0f, toast.h },
                FontStyleId::Small, theme::MainText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        }

        // Extra Bottom Picker Strip for WordXO or NumericalXO
        float pickerH = (info.usesLetterInput || info.usesNumberInput) ? 92.0f : 0.0f;
        RectF boardArea{ boardX, y, boardW, bodyH - pickerH };

        std::vector<std::pair<int, int>> validTargets;
        if (info.isPieceSliding && selectedFromR_ >= 0 && inProg && !controller.is_ai_thinking()) {
            validTargets = sess->valid_destinations(selectedFromR_, selectedFromC_);
        }

        boardRenderer_.draw(ctx, info, *sess, boardArea, mx, my, selectedFromR_, selectedFromC_, validTargets);

        // WordXO A-Z Picker
        if (info.usesLetterInput) {
            RectF bar{ boardX, y + bodyH - 82.0f, boardW, 78.0f };
            ctx.fill_round_rect(bar, 12.0f, theme::SecondaryBg);
            ctx.draw_round_rect(bar, 12.0f, theme::Border, 1.0f);

            float btnW = std::min(34.0f, (bar.w - 28.0f) / 13.0f - 4.0f);
            float rowW = 13.0f * (btnW + 4.0f) - 4.0f;
            float sx = bar.x + (bar.w - rowW) * 0.5f;
            for (int i = 0; i < 26; ++i) {
                int r = i / 13;
                int c = i % 13;
                char ch = static_cast<char>('A' + i);
                RectF br{ sx + c * (btnW + 4.0f), bar.y + 8.0f + r * 32.0f, btnW, 28.0f };
                letterBtns_.push_back({ ch, br });
                bool sel = (selectedLetter_ == ch);
                bool hov = br.contains(mx, my);
                ctx.fill_round_rect(br, 6.0f, sel ? theme::PrimaryTeal : (hov ? theme::CardHoverBg : theme::CardBg));
                ctx.draw_round_rect(br, 6.0f, sel ? theme::PrimaryTeal : theme::Border, 1.0f);
                ctx.draw_text(std::wstring(1, static_cast<wchar_t>(ch)), br, FontStyleId::BodyBold,
                    sel ? theme::rgba(0x0B1320) : theme::MainText,
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            }
        }
        // NumericalXO Available Numbers Picker
        else if (info.usesNumberInput) {
            auto avail = sess->available_numbers();
            if (!avail.empty() && std::find(avail.begin(), avail.end(), selectedNumber_) == avail.end()) {
                selectedNumber_ = avail.front();
            }

            RectF bar{ boardX, y + bodyH - 76.0f, boardW, 70.0f };
            ctx.fill_round_rect(bar, 12.0f, theme::SecondaryBg);
            ctx.draw_round_rect(bar, 12.0f, theme::Border, 1.0f);

            if (!avail.empty()) {
                float btnW = 54.0f;
                float gap = 10.0f;
                float totW = avail.size() * btnW + (avail.size() - 1) * gap;
                float sx = bar.x + (bar.w - totW) * 0.5f;
                for (size_t i = 0; i < avail.size(); ++i) {
                    int num = avail[i];
                    RectF br{ sx + i * (btnW + gap), bar.y + 13.0f, btnW, 44.0f };
                    numberBtns_.push_back({ num, br });
                    bool sel = (selectedNumber_ == num);
                    bool hov = br.contains(mx, my);
                    D2D1_COLOR_F accent = (num % 2 == 1) ? theme::PrimaryTeal : theme::AccentOrange;
                    ctx.fill_round_rect(br, 10.0f, sel ? accent : (hov ? theme::CardHoverBg : theme::CardBg));
                    ctx.draw_round_rect(br, 10.0f, sel ? accent : theme::Border, 1.2f);
                    ctx.draw_text(std::to_wstring(num), br, FontStyleId::Heading,
                        sel ? theme::rgba(0x0B1320) : theme::MainText,
                        DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
                }
            }
        }
    }

    GameplayEvents GameplayScreen::on_mouse_down(
        float mx,
        float my,
        const GameInfo& info,
        GameController& controller,
        AudioManager& audio) {

        GameplayEvents ev;

        if (backRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Navigate);
            ev.backToGames = true;
            return ev;
        }
        if (infoRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Click);
            ev.showInstructions = true;
            return ev;
        }
        if (restartRect_.contains(mx, my)) {
            std::string err;
            controller.restart_match(err);
            on_match_started(&info);
            return ev;
        }
        if (musicBtnRect_.contains(mx, my)) {
            audio.set_music_enabled(!audio.music_enabled());
            audio.play_sfx(SfxId::Click);
            return ev;
        }
        if (sfxBtnRect_.contains(mx, my)) {
            audio.set_sfx_enabled(!audio.sfx_enabled());
            if (audio.sfx_enabled()) audio.play_sfx(SfxId::Click);
            return ev;
        }

        // Letter picker clicks
        for (const auto& lb : letterBtns_) {
            if (lb.rect.contains(mx, my)) {
                selectedLetter_ = static_cast<char>(lb.val);
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        // Number picker clicks
        for (const auto& nb : numberBtns_) {
            if (nb.rect.contains(mx, my)) {
                selectedNumber_ = nb.val;
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        // Board clicks
        const IGameSession* sess = controller.session();
        if (!sess || controller.is_ai_thinking() || sess->status() != bgf::GameStatus::IN_PROGRESS) {
            return ev;
        }
        if (sess->player_type(sess->current_turn()) != bgf::PlayerType::HUMAN) {
            return ev;
        }

        BoardClickResult hit = boardRenderer_.hit_test(mx, my);
        if (!hit.hit) return ev;

        if (info.isPieceSliding) {
            auto dests = (selectedFromR_ >= 0) ? sess->valid_destinations(selectedFromR_, selectedFromC_)
                                               : std::vector<std::pair<int, int>>{};
            bool isDest = std::find(dests.begin(), dests.end(), std::make_pair(hit.row, hit.col)) != dests.end();

            if (selectedFromR_ >= 0 && isDest) {
                if (controller.submit_human_move(hit.row, hit.col, '\0', 0, selectedFromR_, selectedFromC_)) {
                    selectedFromR_ = -1;
                    selectedFromC_ = -1;
                }
                return ev;
            }

            if (hit.row == selectedFromR_ && hit.col == selectedFromC_) {
                selectedFromR_ = -1;
                selectedFromC_ = -1;
                audio.play_sfx(SfxId::Click);
                return ev;
            }

            auto ownDests = sess->valid_destinations(hit.row, hit.col);
            if (!ownDests.empty()) {
                selectedFromR_ = hit.row;
                selectedFromC_ = hit.col;
                controller.clear_feedback();
                audio.play_sfx(SfxId::Click);
            }
            else {
                audio.play_sfx(SfxId::InvalidMove);
            }
            return ev;
        }

        if (info.usesLetterInput) {
            controller.submit_human_move(hit.row, hit.col, selectedLetter_, 0, -1, -1);
            return ev;
        }

        if (info.usesNumberInput) {
            auto avail = sess->available_numbers();
            if (!avail.empty() && std::find(avail.begin(), avail.end(), selectedNumber_) == avail.end()) {
                selectedNumber_ = avail.front();
            }
            controller.submit_human_move(hit.row, hit.col, '\0', selectedNumber_, -1, -1);
            return ev;
        }

        controller.submit_human_move(hit.row, hit.col, '\0', 0, -1, -1);
        return ev;
    }

    bool GameplayScreen::on_char(wchar_t ch, const GameInfo& info, const GameController& controller) {
        const IGameSession* sess = controller.session();
        if (!sess) return false;

        if (info.usesLetterInput) {
            wchar_t up = static_cast<wchar_t>(std::towupper(ch));
            if (up >= L'A' && up <= L'Z') {
                selectedLetter_ = static_cast<char>(up);
                return true;
            }
        }
        else if (info.usesNumberInput && ch >= L'1' && ch <= L'9') {
            int val = ch - L'0';
            auto avail = sess->available_numbers();
            if (std::find(avail.begin(), avail.end(), val) != avail.end()) {
                selectedNumber_ = val;
                return true;
            }
        }
        return false;
    }

} // namespace bv::ui
