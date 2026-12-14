#pragma once

#include "Components/D2DHelpers.h"
#include "Core/AssetManager.h"
#include "Core/GameMetadata.h"

namespace bv::ui {

    enum class CardAction {
        None,
        Play,
        ToggleFavorite,
        ShowInfo
    };

    struct GameCardLayout {
        const GameInfo* game = nullptr;
        RectF cardRect{};
        RectF playRect{};
        RectF favRect{};
        RectF infoRect{};
    };

    class GameCard {
    public:
        static void draw(
            D2DContext& ctx,
            AssetManager& assets,
            const GameInfo& game,
            const RectF& bounds,
            bool isFavorite,
            float mx,
            float my,
            GameCardLayout& outLayout);

        static CardAction hit_test(const GameCardLayout& layout, float mx, float my);
    };

} // namespace bv::ui
