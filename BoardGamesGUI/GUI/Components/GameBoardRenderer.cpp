#include "GameBoardRenderer.h"
#include <algorithm>

namespace bv::ui {

    namespace {
        std::wstring ascii_to_wide(const std::string& s) {
            return std::wstring(s.begin(), s.end());
        }

        void draw_x_glyph(D2DContext& ctx, const RectF& cell, D2D1_COLOR_F col) {
            float cx = cell.x + cell.w * 0.5f;
            float cy = cell.y + cell.h * 0.5f;
            float r = std::min(cell.w, cell.h) * 0.27f;
            float sw = std::clamp(std::min(cell.w, cell.h) * 0.085f, 3.2f, 7.0f);
            auto* b = ctx.brush(col);
            ctx.rt()->DrawLine(D2D1::Point2F(cx - r, cy - r), D2D1::Point2F(cx + r, cy + r), b, sw);
            ctx.rt()->DrawLine(D2D1::Point2F(cx + r, cy - r), D2D1::Point2F(cx - r, cy + r), b, sw);
        }

        void draw_o_glyph(D2DContext& ctx, const RectF& cell, D2D1_COLOR_F col) {
            float cx = cell.x + cell.w * 0.5f;
            float cy = cell.y + cell.h * 0.5f;
            float r = std::min(cell.w, cell.h) * 0.27f;
            float sw = std::clamp(std::min(cell.w, cell.h) * 0.085f, 3.2f, 7.0f);
            ctx.draw_circle(cx, cy, r, col, sw);
        }
    }

    void GameBoardRenderer::draw_cell_symbol(
        D2DContext& ctx,
        const GameInfo& info,
        const std::string& sym,
        const RectF& cell,
        bool isConnectFour) {

        if (sym.empty()) return;

        if (isConnectFour) {
            float cx = cell.x + cell.w * 0.5f;
            float cy = cell.y + cell.h * 0.5f;
            float rad = std::min(cell.w, cell.h) * 0.36f;
            D2D1_COLOR_F col = (sym == "X") ? theme::PrimaryTeal : theme::AccentOrange;
            ctx.fill_circle(cx, cy, rad, col);
            ctx.draw_circle(cx, cy, rad * 0.78f, theme::rgba(0x101827, 0.25f), 2.0f);
            return;
        }

        if (sym == "#" && info.isHiddenBoard) {
            ctx.fill_round_rect(RectF{ cell.x + 8.0f, cell.y + 8.0f, cell.w - 16.0f, cell.h - 16.0f },
                10.0f, theme::rgba(0x20C9A6, 0.14f));
            ctx.draw_round_rect(RectF{ cell.x + 8.0f, cell.y + 8.0f, cell.w - 16.0f, cell.h - 16.0f },
                10.0f, theme::PrimaryTeal, 1.4f);
            ctx.draw_text(L"?", cell, FontStyleId::BoardLarge, theme::AccentOrange,
                DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
            return;
        }

        if (sym == "X" && !info.usesLetterInput && info.id != GameId::SUS) {
            draw_x_glyph(ctx, cell, theme::BrightTeal);
            return;
        }
        if (sym == "O" && !info.usesLetterInput && info.id != GameId::SUS) {
            draw_o_glyph(ctx, cell, theme::AccentOrange);
            return;
        }

        D2D1_COLOR_F col = theme::MainText;
        if (info.id == GameId::SUS) {
            col = (sym == "S") ? theme::BrightTeal : theme::AccentOrange;
        }
        else if (info.id == GameId::NumericalXO) {
            int val = std::atoi(sym.c_str());
            col = (val % 2 == 1) ? theme::BrightTeal : theme::AccentOrange;
        }
        else if (info.id == GameId::WordXO) {
            col = theme::BrightTeal;
        }

        FontStyleId fid = (cell.w >= 86.0f) ? FontStyleId::BoardLarge :
                          ((cell.w >= 62.0f) ? FontStyleId::BoardMed : FontStyleId::BoardSmall);
        ctx.draw_text(ascii_to_wide(sym), cell, fid, col,
            DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
    }

    void GameBoardRenderer::draw(
        D2DContext& ctx,
        const GameInfo& info,
        const IGameSession& session,
        const RectF& area,
        float mx,
        float my,
        int selectedFromR,
        int selectedFromC,
        const std::vector<std::pair<int, int>>& validTargets) {

        cells_.clear();

        auto mat = session.display_matrix();
        int R = session.rows();
        int C = session.cols();
        if (R <= 0 || C <= 0) return;

        float gap = (R >= 6 || C >= 6) ? 8.0f : 12.0f;
        float maxW = area.w - 36.0f;
        float maxH = area.h - 36.0f;
        float cellSize = std::min(
            (maxW - gap * (C - 1)) / static_cast<float>(C),
            (maxH - gap * (R - 1)) / static_cast<float>(R));
        cellSize = std::clamp(cellSize, 40.0f, 124.0f);

        float boardW = C * cellSize + (C - 1) * gap;
        float boardH = R * cellSize + (R - 1) * gap;
        float startX = area.x + (area.w - boardW) * 0.5f;
        float startY = area.y + (area.h - boardH) * 0.5f;

        // Board container card
        RectF frame{ startX - 20.0f, startY - 20.0f, boardW + 40.0f, boardH + 40.0f };
        ctx.fill_round_rect(frame, 18.0f, theme::SecondaryBg);
        ctx.draw_round_rect(frame, 18.0f,
            (info.id == GameId::MisereXO) ? theme::rgba(0xFF5E7A, 0.45f) : theme::Border, 1.4f);

        bool isC4 = (info.id == GameId::FourInARow);
        int hoveredCol = -1;
        if (isC4) {
            for (int c = 0; c < C; ++c) {
                float cx = startX + c * (cellSize + gap);
                if (mx >= cx && mx <= cx + cellSize && my >= startY && my <= startY + boardH) {
                    hoveredCol = c;
                    break;
                }
            }
        }

        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                if (!session.is_cell_interactive(r, c)) continue;

                RectF cell{
                    startX + c * (cellSize + gap),
                    startY + r * (cellSize + gap),
                    cellSize,
                    cellSize
                };
                cells_.push_back({ r, c, cell });

                bool hovered = isC4 ? (c == hoveredCol) : cell.contains(mx, my);
                bool isSelectedSource = (r == selectedFromR && c == selectedFromC);
                bool isValidDest = std::find(validTargets.begin(), validTargets.end(), std::make_pair(r, c)) != validTargets.end();

                if (isC4) {
                    ctx.fill_round_rect(cell, 10.0f, hovered ? theme::rgba(0x20C9A6, 0.10f) : theme::rgba(0x101827, 0.45f));
                    float cx = cell.x + cell.w * 0.5f;
                    float cy = cell.y + cell.h * 0.5f;
                    float rad = cellSize * 0.36f;
                    ctx.fill_circle(cx, cy, rad, theme::MainBg);
                    ctx.draw_circle(cx, cy, rad, hovered ? theme::PrimaryTeal : theme::Border, 1.3f);
                }
                else {
                    D2D1_COLOR_F fill = hovered ? theme::CardHoverBg : theme::CardBg;
                    D2D1_COLOR_F stroke = theme::Border;
                    float sw = 1.2f;

                    if (isSelectedSource) {
                        fill = theme::rgba(0x20C9A6, 0.22f);
                        stroke = theme::BrightTeal;
                        sw = 2.4f;
                    }
                    else if (isValidDest) {
                        fill = theme::rgba(0x20C9A6, hovered ? 0.24f : 0.12f);
                        stroke = theme::PrimaryTeal;
                        sw = 2.0f;
                    }
                    else if (hovered) {
                        stroke = theme::PrimaryTeal;
                        sw = 1.6f;
                    }

                    ctx.fill_round_rect(cell, 12.0f, fill);
                    ctx.draw_round_rect(cell, 12.0f, stroke, sw);

                    if (isValidDest && mat[r][c].empty()) {
                        ctx.fill_circle(cell.x + cell.w * 0.5f, cell.y + cell.h * 0.5f, 8.0f,
                            theme::rgba(0x25E0C0, 0.65f));
                    }
                }

                draw_cell_symbol(ctx, info, mat[r][c], cell, isC4);
            }
        }
    }

    BoardClickResult GameBoardRenderer::hit_test(float mx, float my) const {
        for (const auto& cell : cells_) {
            if (cell.rect.contains(mx, my)) {
                return { true, cell.r, cell.c };
            }
        }
        return {};
    }

} // namespace bv::ui
