#pragma once

#include "Components/D2DHelpers.h"
#include "Core/AudioManager.h"
#include "Core/GameMetadata.h"
#include "Core/GameSession.h"
#include <vector>

namespace bv::ui {

    enum class ResultAction {
        None,
        PlayAgain,
        ChooseAnother,
        BackHome
    };

    class ResultScreen {
    public:
        void open();
        void close();
        bool is_open() const { return open_; }

        void update(double dt);
        void draw(
            D2DContext& ctx,
            const GameInfo& info,
            const IGameSession& session,
            float viewW,
            float viewH,
            float mx,
            float my);

        ResultAction on_mouse_down(float mx, float my, AudioManager& audio);

    private:
        struct Particle {
            float x, y, vx, vy, size;
            bool teal;
        };

        bool open_ = false;
        double animTime_ = 0.0;
        std::vector<Particle> particles_;

        RectF playAgainRect_{};
        RectF chooseAnotherRect_{};
        RectF backHomeRect_{};
    };

} // namespace bv::ui
