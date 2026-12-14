#include "Dialogs.h"
#include <cmath>

namespace bv::ui {

    std::string TextInputBox::utf8_text() const {
        if (text_.empty()) return {};
        int len = WideCharToMultiByte(CP_UTF8, 0, text_.c_str(), static_cast<int>(text_.size()), nullptr, 0, nullptr, nullptr);
        std::string s(len, '\0');
        WideCharToMultiByte(CP_UTF8, 0, text_.c_str(), static_cast<int>(text_.size()), s.data(), len, nullptr, nullptr);
        return s;
    }

    bool TextInputBox::on_mouse_down(float mx, float my) {
        bool hit = bounds_.contains(mx, my);
        focused_ = hit;
        return hit;
    }

    bool TextInputBox::on_char(wchar_t ch) {
        if (!focused_) return false;
        if (ch == L'\b') {
            if (!text_.empty()) {
                text_.pop_back();
                return true;
            }
            return false;
        }
        if (ch == L'\r' || ch == L'\n' || ch == 27 || ch < 32) {
            return false;
        }
        if (text_.size() < maxLen_) {
            text_.push_back(ch);
            return true;
        }
        return false;
    }

    bool TextInputBox::on_key_down(WPARAM vk) {
        if (!focused_) return false;
        if (vk == VK_ESCAPE || vk == VK_RETURN) {
            focused_ = false;
            return true;
        }
        return false;
    }

    void TextInputBox::draw(D2DContext& ctx, double timeSec, bool showSearchIcon) const {
        ctx.fill_round_rect(bounds_, 10.0f, theme::SecondaryBg);
        ctx.draw_round_rect(bounds_, 10.0f, focused_ ? theme::PrimaryTeal : theme::Border, focused_ ? 1.6f : 1.1f);

        float leftPad = 14.0f;
        if (showSearchIcon) {
            ctx.draw_icon(IconKind::Search, bounds_.x + 20.0f, bounds_.y + bounds_.h * 0.5f, 16.0f,
                focused_ ? theme::PrimaryTeal : theme::SecondaryText);
            leftPad = 38.0f;
        }

        RectF textRect{ bounds_.x + leftPad, bounds_.y, bounds_.w - leftPad - 12.0f, bounds_.h };
        if (text_.empty() && !focused_) {
            ctx.draw_text(placeholder_, textRect, FontStyleId::Body, theme::SecondaryText,
                DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        }
        else {
            std::wstring shown = text_;
            if (focused_ && std::fmod(timeSec, 1.0) < 0.52) {
                shown.push_back(L'|');
            }
            ctx.draw_text(shown, textRect, FontStyleId::Body, theme::MainText,
                DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        }
    }

    void InstructionsModal::open(const GameInfo* game) {
        game_ = game;
        closeHovered_ = false;
    }

    void InstructionsModal::close() {
        game_ = nullptr;
    }

    bool InstructionsModal::on_mouse_move(float mx, float my) {
        if (!game_) return false;
        closeHovered_ = closeBtnRect_.contains(mx, my);
        return true;
    }

    bool InstructionsModal::on_mouse_down(float mx, float my) {
        if (!game_) return false;
        if (closeBtnRect_.contains(mx, my) || !panelRect_.contains(mx, my)) {
            close();
            return true;
        }
        return true;
    }

    void InstructionsModal::draw(D2DContext& ctx, float viewW, float viewH) {
        if (!game_) return;

        ctx.rt()->FillRectangle(D2D1::RectF(0, 0, viewW, viewH), ctx.brush(theme::OverlayDim));

        float pw = std::min(680.0f, viewW - 64.0f);
        float ph = std::min(510.0f, viewH - 64.0f);
        panelRect_ = RectF{ (viewW - pw) * 0.5f, (viewH - ph) * 0.5f, pw, ph };

        ctx.fill_round_rect(panelRect_, 16.0f, theme::CardBg);
        ctx.draw_round_rect(panelRect_, 16.0f, theme::PrimaryTeal, 1.6f);

        float x = panelRect_.x + 28.0f;
        float y = panelRect_.y + 24.0f;
        float cw = pw - 56.0f;

        ctx.draw_text(game_->title + L" — Rules & How to Play", RectF{ x, y, cw, 34.0f },
            FontStyleId::Title, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        float bw = 0.0f;
        ctx.draw_badge(x, y + 40.0f, game_->categoryLabel, theme::rgba(0x20C9A6, 0.18f), theme::BrightTeal, &bw);
        if (game_->supportsSmartAI) {
            ctx.draw_badge(x + bw + 8.0f, y + 40.0f, L"SMART AI", theme::rgba(0xFFB454, 0.18f), theme::AccentOrange);
        }

        y += 78.0f;

        auto draw_section = [&](const std::wstring& heading, const std::wstring& body, float h) {
            ctx.draw_text(heading, RectF{ x, y, cw, 20.0f }, FontStyleId::Badge, theme::PrimaryTeal);
            y += 20.0f;
            ctx.draw_text(body, RectF{ x, y, cw, h }, FontStyleId::Body, theme::MainText,
                DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
            y += h + 10.0f;
        };

        draw_section(L"OBJECTIVE", game_->instructions.objective, 40.0f);
        draw_section(L"BOARD DIMENSIONS", game_->instructions.dimensions, 24.0f);

        ctx.draw_text(L"RULES", RectF{ x, y, cw, 20.0f }, FontStyleId::Badge, theme::PrimaryTeal);
        y += 22.0f;
        for (const auto& r : game_->instructions.rules) {
            ctx.draw_text(L"•  " + r, RectF{ x + 4.0f, y, cw - 8.0f, 36.0f }, FontStyleId::Body, theme::SecondaryText,
                DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
            y += 34.0f;
        }
        y += 6.0f;

        draw_section(L"WINNING CONDITION", game_->instructions.winCondition, 42.0f);

        closeBtnRect_ = RectF{ panelRect_.x + pw - 138.0f, panelRect_.y + ph - 58.0f, 110.0f, 36.0f };
        ctx.draw_button(closeBtnRect_, L"Got It", ButtonVariant::PrimaryTeal, closeHovered_);
    }

} // namespace bv::ui
