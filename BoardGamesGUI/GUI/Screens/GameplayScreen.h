#pragma once

#include "Components/D2DHelpers.h"
#include "Components/GameBoardRenderer.h"
#include "Core/AudioManager.h"
#include "Core/GameController.h"
#include "Core/GameMetadata.h"
#include <vector>

namespace bv::ui {

    struct GameplayEvents {
        bool backToGames = false;
        bool showInstructions = false;
        bool matchCompleted = false;
    };

    class GameplayScreen {
    public:
        void on_match_started(const GameInfo* info);
        void update(double dt, const GameController& controller, bool& outOpenResult);

        void draw(
            D2DContext& ctx,
            const GameInfo& info,
            const GameController& controller,
            const AudioManager& audio,
            const RectF& contentBounds,
            float mx,
            float my,
            double timeSec);

        GameplayEvents on_mouse_down(
            float mx,
            float my,
            const GameInfo& info,
            GameController& controller,
            AudioManager& audio);

        bool on_char(wchar_t ch, const GameInfo& info, const GameController& controller);

    private:
        struct PickerBtn {
            int val;
            RectF rect;
        };

        void draw_player_panel(
            D2DContext& ctx,
            const GameInfo& info,
            const IGameSession& session,
            int idx,
            const RectF& rect,
            bool activeTurn,
            int scoreVal);

        GameBoardRenderer boardRenderer_;
        char selectedLetter_ = 'A';
        int selectedNumber_ = 1;
        int selectedFromR_ = -1;
        int selectedFromC_ = -1;

        double endDelayTimer_ = 0.0;
        bool resultTriggered_ = false;

        RectF backRect_{};
        RectF infoRect_{};
        RectF restartRect_{};
        RectF musicBtnRect_{};
        RectF sfxBtnRect_{};
        std::vector<PickerBtn> letterBtns_;
        std::vector<PickerBtn> numberBtns_;
    };

} // namespace bv::ui
