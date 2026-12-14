#pragma once

#include "Components/D2DHelpers.h"
#include "Core/AssetManager.h"
#include "Core/AudioManager.h"
#include <string>

namespace bv::ui {

    class SplashScreen {
    public:
        void reset();
        void update(double dt, AssetManager& assets, AudioManager& audio);
        void draw(D2DContext& ctx, AssetManager& assets, float viewW, float viewH, float mx, float my);

        bool on_mouse_down(float mx, float my);
        bool on_key_down(WPARAM vk);
        bool is_finished() const { return finished_; }

    private:
        void finish_loading_immediately(AssetManager& assets, AudioManager& audio);

        double elapsed_ = 0.0;
        double finishHold_ = 0.0;
        bool audioInitDone_ = false;
        bool skipped_ = false;
        bool finished_ = false;
        std::wstring statusLabel_ = L"Preparing your game universe...";
        RectF skipRect_{};
    };

} // namespace bv::ui
