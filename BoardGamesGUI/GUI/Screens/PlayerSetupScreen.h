#pragma once

#include "Components/D2DHelpers.h"
#include "Components/Dialogs.h"
#include "Core/AssetManager.h"
#include "Core/AudioManager.h"
#include "Core/GameMetadata.h"
#include "Core/GameSession.h"
#include "Core/UserProfileStore.h"
#include <vector>

namespace bv::ui {

    struct SetupEvents {
        bool goBack = false;
        bool startMatch = false;
        bool showInstructions = false;
        GameSetupConfig config{};
    };

    class PlayerSetupScreen {
    public:
        void configure_for_game(const GameInfo* game, const UserProfileStore& profile);
        const GameInfo* game() const { return game_; }

        void draw(
            D2DContext& ctx,
            AssetManager& assets,
            const RectF& contentBounds,
            float mx,
            float my,
            double timeSec);

        SetupEvents on_mouse_down(float mx, float my, AudioManager& audio);
        bool on_char(wchar_t ch);
        bool on_key_down(WPARAM vk);

    private:
        struct TypePill {
            int slot; // 0 or 1
            bgf::PlayerType type;
            std::wstring label;
            RectF rect;
        };

        struct OptionPill {
            int value;
            std::wstring label;
            RectF rect;
        };

        const GameInfo* game_ = nullptr;
        bgf::PlayerType p1Type_ = bgf::PlayerType::HUMAN;
        bgf::PlayerType p2Type_ = bgf::PlayerType::RANDOM;
        TextInputBox p1NameBox_;
        TextInputBox p2NameBox_;
        char susP1Sym_ = 'S';
        int aiDepth_ = 4;
        std::wstring validationError_;

        RectF backRect_{};
        RectF infoRect_{};
        RectF startRect_{};
        std::vector<TypePill> typePills_;
        std::vector<OptionPill> susPills_;
        std::vector<OptionPill> depthPills_;
    };

} // namespace bv::ui
