#pragma once

#include "Components/D2DHelpers.h"
#include "Core/GameMetadata.h"
#include <string>

namespace bv::ui {

    class TextInputBox {
    public:
        void set_bounds(const RectF& r) { bounds_ = r; }
        const RectF& bounds() const { return bounds_; }

        void set_placeholder(const std::wstring& ph) { placeholder_ = ph; }
        void set_text(const std::wstring& t) { text_ = t; }
        const std::wstring& text() const { return text_; }
        std::string utf8_text() const;

        void set_focused(bool f) { focused_ = f; }
        bool focused() const { return focused_; }
        void set_max_len(size_t m) { maxLen_ = m; }

        bool on_mouse_down(float mx, float my);
        bool on_char(wchar_t ch);
        bool on_key_down(WPARAM vk);

        void draw(D2DContext& ctx, double timeSec, bool showSearchIcon = false) const;

    private:
        RectF bounds_{};
        std::wstring text_;
        std::wstring placeholder_;
        bool focused_ = false;
        size_t maxLen_ = 28;
    };

    class InstructionsModal {
    public:
        void open(const GameInfo* game);
        void close();
        bool is_open() const { return game_ != nullptr; }

        bool on_mouse_move(float mx, float my);
        bool on_mouse_down(float mx, float my);
        void draw(D2DContext& ctx, float viewW, float viewH);

    private:
        const GameInfo* game_ = nullptr;
        RectF closeBtnRect_{};
        RectF panelRect_{};
        bool closeHovered_ = false;
    };

} // namespace bv::ui
