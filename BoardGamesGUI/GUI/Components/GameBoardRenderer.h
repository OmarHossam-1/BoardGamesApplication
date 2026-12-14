#pragma once

#include "Components/D2DHelpers.h"
#include "Core/GameMetadata.h"
#include "Core/GameSession.h"
#include <utility>
#include <vector>

namespace bv::ui {

    struct BoardClickResult {
        bool hit = false;
        int row = -1;
        int col = -1;
    };

    class GameBoardRenderer {
    public:
        void draw(
            D2DContext& ctx,
            const GameInfo& info,
            const IGameSession& session,
            const RectF& area,
            float mx,
            float my,
            int selectedFromR,
            int selectedFromC,
            const std::vector<std::pair<int, int>>& validTargets);

        BoardClickResult hit_test(float mx, float my) const;

    private:
        struct CellBox {
            int r;
            int c;
            RectF rect;
        };

        void draw_cell_symbol(
            D2DContext& ctx,
            const GameInfo& info,
            const std::string& sym,
            const RectF& cell,
            bool isConnectFour);

        std::vector<CellBox> cells_;
    };

} // namespace bv::ui
