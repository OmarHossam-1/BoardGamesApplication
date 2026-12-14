#include "ResultScreen.h"
#include <cmath>
#include <cstdlib>

namespace bv::ui {

    namespace {
        std::wstring utf8_to_wide(const std::string& s) {
            if (s.empty()) return {};
            int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
            std::wstring w(len, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), len);
            return w;
        }
    }

    void ResultScreen::open() {
        open_ = true;
        animTime_ = 0.0;
        particles_.clear();
        for (int i = 0; i < 42; ++i) {
            float rx = static_cast<float>(std::rand() % 1000) / 1000.0f;
            float ry = static_cast<float>(std::rand() % 400) / 1000.0f;
            float vx = (static_cast<float>(std::rand() % 200) - 100.0f) * 0.6f;
            float vy = 55.0f + static_cast<float>(std::rand() % 120);
            float sz = 4.0f + static_cast<float>(std::rand() % 5);
            particles_.push_back({ rx, ry, vx, vy, sz, (i % 2 == 0) });
        }
    }

    void ResultScreen::close() {
        open_ = false;
    }

    void ResultScreen::update(double dt) {
        if (!open_) return;
        animTime_ += dt;
        for (auto& p : particles_) {
            p.x += (p.vx * static_cast<float>(dt)) / 1280.0f;
            p.y += (p.vy * static_cast<float>(dt)) / 720.0f;
            if (p.y > 1.05f) {
                p.y = -0.05f;
                p.x = static_cast<float>(std::rand() % 1000) / 1000.0f;
            }
        }
    }

    void ResultScreen::draw(
        D2DContext& ctx,
        const GameInfo& info,
        const IGameSession& session,
        float viewW,
        float viewH,
        float mx,
        float my) {

        if (!open_) return;

        ctx.rt()->FillRectangle(D2D1::RectF(0, 0, viewW, viewH), ctx.brush(theme::OverlayDim));

        bool isDraw = (session.status() == bgf::GameStatus::DRAW);
        int winnerIdx = session.winner_index();

        // Subtle celebratory particles only on Victory (not Draw)
        if (!isDraw && winnerIdx >= 0) {
            for (const auto& p : particles_) {
                D2D1_COLOR_F col = p.teal ? theme::rgba(0x20C9A6, 0.72f) : theme::rgba(0xFFB454, 0.75f);
                ctx.fill_circle(p.x * viewW, p.y * viewH, p.size, col);
            }
        }

        float pw = std::min(540.0f, viewW - 64.0f);
        float ph = 370.0f;
        RectF panel{ (viewW - pw) * 0.5f, (viewH - ph) * 0.5f, pw, ph };

        D2D1_COLOR_F borderCol = isDraw ? theme::Border : theme::AccentOrange;
        ctx.fill_round_rect(panel, 18.0f, theme::CardBg);
        ctx.draw_round_rect(panel, 18.0f, borderCol, 2.0f);

        float cx = panel.x + pw * 0.5f;
        float y = panel.y + 30.0f;

        if (isDraw) {
            ctx.draw_badge(cx - 56.0f, y, L"MATCH DRAW", theme::SecondaryBg, theme::SecondaryText);
            y += 42.0f;
            ctx.draw_text(L"It's a Draw!", RectF{ panel.x + 28.0f, y, pw - 56.0f, 44.0f },
                FontStyleId::Hero, theme::MainText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            y += 54.0f;
            ctx.draw_text(L"Both players finished evenly in " + info.title + L".",
                RectF{ panel.x + 36.0f, y, pw - 72.0f, 44.0f },
                FontStyleId::Body, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        }
        else {
            ctx.draw_badge(cx - 58.0f, y, L"VICTORY!", theme::AccentOrange, theme::rgba(0x101827));
            y += 42.0f;

            std::wstring winName = (winnerIdx >= 0) ? utf8_to_wide(session.player_name(winnerIdx)) : L"Winner";
            ctx.draw_text(winName + L" Wins!", RectF{ panel.x + 24.0f, y, pw - 48.0f, 46.0f },
                FontStyleId::Hero, theme::BrightTeal, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            y += 54.0f;

            if (winnerIdx >= 0) {
                std::wstring sym = utf8_to_wide(session.player_symbol_label(winnerIdx));
                std::wstring msg = L"Winning Symbol: " + sym + L"   •   " + utf8_to_wide(session.status_message());
                ctx.draw_text(msg, RectF{ panel.x + 28.0f, y, pw - 56.0f, 28.0f },
                    FontStyleId::Subhead, theme::AccentOrange, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
            }
            y += 38.0f;
            auto scores = session.live_scores();
            if (scores.first >= 0) {
                std::wstring scoreTxt = utf8_to_wide(session.player_name(0)) + L": " + std::to_wstring(scores.first) +
                    L"   —   " + utf8_to_wide(session.player_name(1)) + L": " + std::to_wstring(scores.second);
                ctx.draw_text(scoreTxt, RectF{ panel.x + 28.0f, y, pw - 56.0f, 26.0f },
                    FontStyleId::BodyBold, theme::MainText, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            }
        }

        // Action Buttons
        float btnY = panel.y + ph - 122.0f;
        playAgainRect_ = RectF{ panel.x + 40.0f, btnY, pw - 80.0f, 44.0f };
        ctx.draw_button(playAgainRect_, L"Play Again", ButtonVariant::PrimaryTeal, playAgainRect_.contains(mx, my), false, 10.0f);

        float halfW = (pw - 92.0f) * 0.5f;
        chooseAnotherRect_ = RectF{ panel.x + 40.0f, btnY + 56.0f, halfW, 40.0f };
        backHomeRect_      = RectF{ panel.x + 52.0f + halfW, btnY + 56.0f, halfW, 40.0f };
        ctx.draw_button(chooseAnotherRect_, L"Choose Another Game", ButtonVariant::Secondary, chooseAnotherRect_.contains(mx, my), false, 10.0f);
        ctx.draw_button(backHomeRect_, L"Back to Home", ButtonVariant::Secondary, backHomeRect_.contains(mx, my), false, 10.0f);
    }

    ResultAction ResultScreen::on_mouse_down(float mx, float my, AudioManager& audio) {
        if (!open_) return ResultAction::None;
        if (playAgainRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Restart);
            return ResultAction::PlayAgain;
        }
        if (chooseAnotherRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Navigate);
            return ResultAction::ChooseAnother;
        }
        if (backHomeRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Navigate);
            return ResultAction::BackHome;
        }
        return ResultAction::None;
    }

} // namespace bv::ui
