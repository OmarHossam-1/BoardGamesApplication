#include "GameRegistry.h"
#include <algorithm>
#include <cwctype>

namespace bv {

    namespace {
        std::wstring to_lower_copy(const std::wstring& s) {
            std::wstring out = s;
            std::transform(out.begin(), out.end(), out.begin(),
                [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
            return out;
        }
    }

    const GameRegistry& GameRegistry::instance() {
        static GameRegistry reg;
        return reg;
    }

    GameRegistry::GameRegistry() {
        games_ = {
            // 1. SUS (Individual, Smart AI)
            {
                GameId::SUS,
                "sus",
                L"SUS",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid3x3,
                L"Place S or U on a 3x3 grid to score the most S-U-S sequences before the board fills.",
                L"2 Players",
                L"Images\\Games\\sus.png",
                true, true, false, 4, true, false, false, false, false, true,
                {
                    L"Score more \"S-U-S\" sequences than your opponent before all 9 cells are filled.",
                    L"3 x 3 Grid (9 cells)",
                    {
                        L"Player 1 chooses either 'S' or 'U'; Player 2 uses the other letter.",
                        L"Players take turns placing their assigned letter in any empty square.",
                        L"Each newly completed horizontal, vertical, or diagonal S-U-S line awards 1 point to the player whose move completed it."
                    },
                    L"When all 9 squares are filled, the player with the higher S-U-S score wins (equal scores result in a draw)."
                }
            },
            // 2. Four-in-a-Row (Individual, Smart AI)
            {
                GameId::FourInARow,
                "four_in_a_row",
                L"Four-in-a-Row",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid6x7,
                L"Drop X and O marks into a 6x7 vertical grid to connect four in any direction.",
                L"2 Players",
                L"Images\\Games\\four_in_a_row.png",
                true, true, false, 4, false, false, false, false, false, true,
                {
                    L"Connect four of your marks in a continuous horizontal, vertical, or diagonal line.",
                    L"6 Rows x 7 Columns (42 cells)",
                    {
                        L"Select any column with at least one empty space.",
                        L"Your mark ('X' or 'O') drops to the lowest available square in that column.",
                        L"Full columns cannot be played."
                    },
                    L"First player to form 4 in a row wins; if all 42 cells fill without a line of 4, the match is a draw."
                }
            },
            // 3. 5x5 Tic-Tac-Toe (Individual, Smart AI)
            {
                GameId::FiveByFiveXO,
                "five_by_five",
                L"5x5 Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid5x5,
                L"Outscore your rival across a 5x5 arena by forming the most three-in-a-row chains.",
                L"2 Players",
                L"Images\\Games\\five_by_five.png",
                true, true, false, 4, false, false, false, false, false, false,
                {
                    L"Accumulate more 3-in-a-row sequences than your opponent across 24 total turns.",
                    L"5 x 5 Grid (24 moves played, 1 empty square remains)",
                    {
                        L"Players alternate placing 'X' and 'O' on empty cells.",
                        L"Every contiguous 3-in-a-row (horizontal, vertical, or diagonal) counts toward your total.",
                        L"Play stops after 24 moves (12 per player)."
                    },
                    L"After 24 moves, the player with more 3-in-a-row sequences wins; equal counts result in a draw."
                }
            },
            // 4. Word Tic-Tac-Toe (Individual, Smart AI)
            {
                GameId::WordXO,
                "word_xo",
                L"Word Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid3x3,
                L"Place letters A-Z on a 3x3 board to complete a valid three-letter dictionary word.",
                L"2 Players",
                L"Images\\Games\\word_xo.png",
                true, true, false, 4, false, true, false, false, false, false,
                {
                    L"Be the first player to form a valid 3-letter English word horizontally, vertically, or diagonally.",
                    L"3 x 3 Grid (Letters A-Z, validated against dic.txt)",
                    {
                        L"Choose any letter from A to Z and place it into an empty square.",
                        L"Players may build upon letters already placed on the board.",
                        L"Words are checked left-to-right, top-to-bottom, and along both main diagonals."
                    },
                    L"First player to complete a valid 3-letter word wins; filling all 9 cells with no valid word is a draw."
                }
            },
            // 5. Misere Tic-Tac-Toe (Individual, Smart AI via MisereBoardAdapter)
            {
                GameId::MisereXO,
                "misere",
                L"Misere Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid3x3,
                L"Inverse Tic-Tac-Toe: avoid making three in a row and force your opponent into the trap.",
                L"2 Players",
                L"Images\\Games\\misere.png",
                true, true, false, 4, false, false, false, false, false, false,
                {
                    L"Force your opponent to complete three of their own marks in a line while avoiding doing so yourself.",
                    L"3 x 3 Grid (Inverse Rules)",
                    {
                        L"Players alternate placing 'X' and 'O' on empty squares.",
                        L"Completing 3 of your own symbol in a row, column, or diagonal causes you to LOSE immediately."
                    },
                    L"A player wins when their opponent forms three-in-a-row; if all 9 cells fill safely, the game is a draw."
                }
            },
            // 6. Diamond Tic-Tac-Toe (Individual, Smart AI)
            {
                GameId::DiamondXO,
                "diamond",
                L"Diamond Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Diamond5x5,
                L"Strategize on a 13-cell diamond grid to simultaneously form a line of 4 and a line of 3.",
                L"2 Players",
                L"Images\\Games\\diamond.png",
                true, true, false, 4, false, false, false, false, false, false,
                {
                    L"Simultaneously hold a line of 4+ marks and a line of 3+ marks in two different directions.",
                    L"5 x 5 Diamond Mask (13 playable cells)",
                    {
                        L"Only the 13 cells inside the diamond (|r-2| + |c-2| <= 2) are playable.",
                        L"Players alternate placing 'X' and 'O' in empty diamond cells.",
                        L"The line of 4 and line of 3 must run in different directions (horizontal, vertical, or either diagonal)."
                    },
                    L"First player to satisfy both lines simultaneously wins; filling all 13 cells without a winner is a draw."
                }
            },
            // 7. 4x4 Tic-Tac-Toe (Individual, Smart AI with depth)
            {
                GameId::FourByFourXO,
                "four_by_four",
                L"4x4 Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Grid4x4Slide,
                L"Slide your starting tokens orthogonally across a 4x4 grid to align three in a row.",
                L"2 Players",
                L"Images\\Games\\four_by_four.png",
                true, true, true, 4, false, false, false, true, false, false,
                {
                    L"Slide one of your 4 tokens each turn to align three of your tokens in a row, column, or diagonal.",
                    L"4 x 4 Grid (4 tokens per player)",
                    {
                        L"Each player starts with 4 tokens arranged on rows 0 and 3.",
                        L"Click one of your tokens, then click an adjacent empty square (up, down, left, or right).",
                        L"Diagonal slides and jumping over tokens are not allowed."
                    },
                    L"First player to align 3 tokens horizontally, vertically, or diagonally wins; draws if 100 moves pass or no valid slide exists."
                }
            },
            // 8. Pyramid Tic-Tac-Toe (Individual, Smart AI)
            {
                GameId::PyramidXO,
                "pyramid",
                L"Pyramid Tic-Tac-Toe",
                L"Individual",
                GameCategory::Individual,
                BoardLayoutKind::Pyramid3x5,
                L"Battle across a stepped 1-3-5 pyramid board to align three marks horizontally, vertically, or diagonally.",
                L"2 Players",
                L"Images\\Games\\pyramid.png",
                true, true, false, 4, false, false, false, false, false, false,
                {
                    L"Align three of your marks across the 9 stepped pyramid squares.",
                    L"3 x 5 Pyramid (1 + 3 + 5 = 9 valid cells)",
                    {
                        L"Players alternate placing 'X' and 'O' in any empty pyramid cell.",
                        L"Winning lines include the vertical center column, both diagonals from the apex, the middle row, and any 3 consecutive base cells."
                    },
                    L"First player to complete 3 in a row wins; filling all 9 cells with no line is a draw."
                }
            },
            // 9. Numerical Tic-Tac-Toe (Group, NO Smart AI)
            {
                GameId::NumericalXO,
                "numerical",
                L"Numerical Tic-Tac-Toe",
                L"Group",
                GameCategory::Group,
                BoardLayoutKind::Grid3x3,
                L"Use odd and even numbers (1-9) without repeats to make any line sum to exactly 15.",
                L"2 Players",
                L"Images\\Games\\numerical.png",
                true, false, false, 0, false, false, true, false, false, false,
                {
                    L"Complete a row, column, or diagonal of three numbers that add up to exactly 15.",
                    L"3 x 3 Grid (Digits 1 through 9)",
                    {
                        L"Player 1 uses odd numbers (1, 3, 5, 7, 9); Player 2 uses even numbers (2, 4, 6, 8).",
                        L"Each number may be used only once in the entire match.",
                        L"Select an available number, then click an empty cell to place it."
                    },
                    L"Whoever places the number completing a sum of 15 wins; if all 9 cells fill with no line summing to 15, it is a draw."
                }
            },
            // 10. Infinity Tic-Tac-Toe (Group, NO Smart AI)
            {
                GameId::InfinityXO,
                "infinity",
                L"Infinity Tic-Tac-Toe",
                L"Group",
                GameCategory::Group,
                BoardLayoutKind::Grid3x3,
                L"Classic 3x3 with a twist: after 6 moves, the oldest mark vanishes after every turn!",
                L"2 Players",
                L"Images\\Games\\infinity.png",
                true, false, false, 0, false, false, false, false, false, false,
                {
                    L"Align three of your marks in a row before your oldest pieces vanish from the board.",
                    L"3 x 3 Grid (Max 6 active marks on board)",
                    {
                        L"Players alternate placing 'X' and 'O' on empty cells.",
                        L"Starting on the 7th total move, the oldest mark on the board disappears after each placement.",
                        L"Because old marks vanish, the game never ends in a draw."
                    },
                    L"First player to achieve 3 in a row wins!"
                }
            },
            // 11. Memory Tic-Tac-Toe (Group, NO Smart AI)
            {
                GameId::MemoryXO,
                "memory",
                L"Memory Tic-Tac-Toe",
                L"Group",
                GameCategory::Group,
                BoardLayoutKind::Grid3x3,
                L"Every mark is hidden immediately after placement — rely on memory to align three!",
                L"2 Players",
                L"Images\\Games\\memory.png",
                true, false, false, 0, false, false, false, false, true, false,
                {
                    L"Align three hidden marks in a row while remembering every square already claimed.",
                    L"3 x 3 Grid (Hidden Board)",
                    {
                        L"Marks are masked as hidden tiles immediately after they are placed.",
                        L"Selecting a cell that is already occupied wastes your turn without placing a mark!",
                        L"All marks are revealed automatically once the game ends."
                    },
                    L"First player with 3 hidden marks in a row wins; filling all 9 empty cells without a winner is a draw."
                }
            },
            // 12. Classic Tic-Tac-Toe (Classic, Smart AI)
            {
                GameId::ClassicXO,
                "classic_xo",
                L"Classic Tic-Tac-Toe",
                L"Classic",
                GameCategory::Classic,
                BoardLayoutKind::Grid3x3,
                L"The timeless 3x3 battle of X and O — test your strategy against an unbeatable Minimax AI.",
                L"2 Players",
                L"Images\\Games\\classic_xo.png",
                true, true, false, 4, false, false, false, false, false, true,
                {
                    L"Align three of your 'X' or 'O' marks horizontally, vertically, or diagonally.",
                    L"3 x 3 Grid",
                    {
                        L"Player 1 plays 'X' and Player 2 plays 'O'.",
                        L"Players take turns placing one mark in any empty square."
                    },
                    L"First player to form 3 in a row wins; if all 9 squares fill with no winner, it is a draw."
                }
            }
        };
    }

    const GameInfo* GameRegistry::find_by_id(GameId id) const {
        for (const auto& g : games_) {
            if (g.id == id) return &g;
        }
        return nullptr;
    }

    const GameInfo* GameRegistry::find_by_key(const std::string& key) const {
        for (const auto& g : games_) {
            if (g.key == key) return &g;
        }
        return nullptr;
    }

    std::vector<const GameInfo*> GameRegistry::filter_games(
        CategoryFilter category,
        const std::wstring& searchQuery,
        bool favoritesOnly,
        const std::vector<std::string>& favoriteKeys) const {

        std::vector<const GameInfo*> out;
        std::wstring q = to_lower_copy(searchQuery);

        for (const auto& g : games_) {
            if (category == CategoryFilter::Individual && g.category != GameCategory::Individual) continue;
            if (category == CategoryFilter::Group && g.category != GameCategory::Group) continue;
            if (category == CategoryFilter::Classic && g.category != GameCategory::Classic) continue;

            if (favoritesOnly) {
                if (std::find(favoriteKeys.begin(), favoriteKeys.end(), g.key) == favoriteKeys.end()) {
                    continue;
                }
            }

            if (!q.empty()) {
                std::wstring titleL = to_lower_copy(g.title);
                std::wstring descL = to_lower_copy(g.shortDescription);
                std::wstring catL = to_lower_copy(g.categoryLabel);
                if (titleL.find(q) == std::wstring::npos &&
                    descL.find(q) == std::wstring::npos &&
                    catL.find(q) == std::wstring::npos) {
                    continue;
                }
            }

            out.push_back(&g);
        }
        return out;
    }

    std::vector<const GameInfo*> GameRegistry::featured_games() const {
        std::vector<const GameInfo*> out;
        for (const auto& g : games_) {
            if (g.isFeatured) out.push_back(&g);
        }
        return out;
    }

    int GameRegistry::count_category(GameCategory cat) const {
        int c = 0;
        for (const auto& g : games_) {
            if (g.category == cat) ++c;
        }
        return c;
    }

} // namespace bv
