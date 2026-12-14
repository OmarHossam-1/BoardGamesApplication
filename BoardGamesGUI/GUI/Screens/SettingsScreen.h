#pragma once

#include "Components/D2DHelpers.h"
#include "Components/Dialogs.h"
#include "Core/AudioManager.h"
#include "Core/UserProfileStore.h"

namespace bv::ui {

    class SettingsScreen {
    public:
        void sync_from_store(const UserProfileStore& store);

        void draw(
            D2DContext& ctx,
            const UserProfileStore& store,
            const AudioManager& audio,
            const RectF& contentBounds,
            float mx,
            float my,
            double timeSec);

        void on_mouse_down(float mx, float my, UserProfileStore& store, AudioManager& audio);
        void on_mouse_move(float mx, float my, bool leftDown, UserProfileStore& store, AudioManager& audio);
        void on_mouse_up(UserProfileStore& store, AudioManager& audio);
        bool on_char(wchar_t ch, UserProfileStore& store);
        bool on_key_down(WPARAM vk, UserProfileStore& store);

    private:
        enum class DragSlider { None, Music, Sfx };

        void update_slider_from_x(float mx, UserProfileStore& store, AudioManager& audio);

        TextInputBox profileNameBox_;
        RectF musicToggleRect_{};
        RectF musicSliderRect_{};
        RectF sfxToggleRect_{};
        RectF sfxSliderRect_{};
        RectF maxToggleRect_{};
        DragSlider dragging_ = DragSlider::None;
    };

} // namespace bv::ui
