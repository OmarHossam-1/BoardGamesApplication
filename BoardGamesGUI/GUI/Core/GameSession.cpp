#include "GameSession.h"
#include "DiamondBoard.h"
#include "FiveByFiveXO.h"
#include "FourByFour_Game.h"
#include "FourInARow.h"
#include "InfinityTicTacToe.h"
#include "MemoryXO.h"
#include "MisereBoard.h"
#include "NumericalXO.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "WordXO.h"
#include "XO_Game.h"

namespace bv {

    // GUI-side adapter for MisereBoard fixing undo_move() without modifying MisereBoard.h/.cpp
    class MisereBoardAdapter : public MisereBoard {
    public:
        using MisereBoard::MisereBoard;

        bool undo_move(const bgf::Move<char>& move) override {
            int x = move.get_x();
            int y = move.get_y();
            if (!in_bounds(x, y) || board[x][y] == ' ') {
                return false;
            }
            board[x][y] = ' ';
            n_moves--;
            return true;
        }

        std::unique_ptr<bgf::Board<char>> clone() const override {
            return std::make_unique<MisereBoardAdapter>(*this);
        }
    };

    template <typename T>
    class TypedGameSession : public IGameSession {
    protected:
        GameId id_;
        std::shared_ptr<bgf::Board<T>> board_;
        std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
        std::unique_ptr<bgf::GameEngine<T>> engine_;

    public:
        TypedGameSession(
            GameId id,
            std::shared_ptr<bgf::Board<T>> board,
            std::array<std::shared_ptr<bgf::Player<T>>, 2> players)
            : id_(id), board_(std::move(board)), players_(std::move(players)) {
            engine_ = std::make_unique<bgf::GameEngine<T>>(board_, players_, nullptr);
        }

        GameId game_id() const override { return id_; }
        bgf::GameStatus status() const override { return engine_->get_status(); }
        std::string status_message() const override { return engine_->get_status_message(); }

        int current_turn() const override {
            const bgf::Player<T>* active = &engine_->get_current_player();
            return (active == players_[0].get()) ? 0 : 1;
        }

        int winner_index() const override {
            bgf::GameStatus st = engine_->get_status();
            if (st == bgf::GameStatus::WIN) return current_turn();
            if (st == bgf::GameStatus::LOSE) return 1 - current_turn();
            return -1;
        }

        std::string player_name(int idx) const override {
            return players_[idx]->get_name();
        }

        bgf::PlayerType player_type(int idx) const override {
            return players_[idx]->get_type();
        }

        int rows() const override { return board_->get_rows(); }
        int cols() const override { return board_->get_columns(); }
        int move_count() const override { return board_->get_n_moves(); }

        bool is_cell_interactive(int r, int c) const override {
            if (!board_->in_bounds(r, c)) return false;
            if (id_ == GameId::DiamondXO) {
                auto* db = dynamic_cast<const DiamondBoard*>(board_.get());
                return db && db->is_inside_diamond(r, c);
            }
            if (id_ == GameId::PyramidXO) {
                auto* pb = dynamic_cast<const PyramidBoard*>(board_.get());
                return pb && pb->is_valid_cell(r, c);
            }
            return true;
        }

        std::vector<std::pair<int, int>> valid_destinations(int fromR, int fromC) const override {
            std::vector<std::pair<int, int>> out;
            if (id_ != GameId::FourByFourXO) return out;

            T sym = players_[current_turn()]->get_symbol();
            auto moves = board_->get_valid_moves(sym);
            for (const auto& m : moves) {
                if (m.has_origin()) {
                    auto orig = m.get_origin().value();
                    if (orig.first == fromR && orig.second == fromC) {
                        out.emplace_back(m.get_x(), m.get_y());
                    }
                }
            }
            return out;
        }

        bool was_last_move_wasted() const override {
            if (id_ == GameId::MemoryXO) {
                auto* mb = dynamic_cast<const MemoryXOBoard*>(board_.get());
                return mb && mb->was_last_move_wasted();
            }
            return false;
        }

        bool step_ai() override {
            return engine_->step_ai();
        }
    };

    class CharGameSession final : public TypedGameSession<char> {
    public:
        using TypedGameSession<char>::TypedGameSession;

        std::string player_symbol_label(int idx) const override {
            if (id_ == GameId::WordXO) return "A-Z";
            return std::string(1, players_[idx]->get_symbol());
        }

        std::vector<std::vector<std::string>> display_matrix() const override {
            auto mat = board_->get_display_matrix();
            int R = static_cast<int>(mat.size());
            int C = R > 0 ? static_cast<int>(mat[0].size()) : 0;
            std::vector<std::vector<std::string>> out(R, std::vector<std::string>(C));

            for (int r = 0; r < R; ++r) {
                for (int c = 0; c < C; ++c) {
                    char ch = mat[r][c];
                    if (id_ == GameId::MemoryXO) {
                        if (ch == '#') out[r][c] = "#";
                        else if (ch == ' ' || ch == '.') out[r][c] = "";
                        else out[r][c] = std::string(1, ch);
                    }
                    else if (id_ == GameId::DiamondXO) {
                        if (!is_cell_interactive(r, c) || ch == ' ' || ch == '#') out[r][c] = "";
                        else out[r][c] = std::string(1, ch);
                    }
                    else {
                        if (ch == ' ' || ch == '.') out[r][c] = "";
                        else out[r][c] = std::string(1, ch);
                    }
                }
            }
            return out;
        }

        std::vector<int> available_numbers() const override { return {}; }

        std::pair<int, int> live_scores() const override {
            if (id_ == GameId::SUS) {
                auto* sb = dynamic_cast<const SUS_Board*>(board_.get());
                if (sb) {
                    return { sb->get_score(players_[0]->get_symbol()),
                             sb->get_score(players_[1]->get_symbol()) };
                }
            }
            else if (id_ == GameId::FiveByFiveXO) {
                auto* fb = dynamic_cast<const FiveByFiveBoard*>(board_.get());
                if (fb) {
                    return { fb->count_three(players_[0]->get_symbol()),
                             fb->count_three(players_[1]->get_symbol()) };
                }
            }
            return { -1, -1 };
        }

        bool submit_human_move(int r, int c, char extraChar, int /*extraInt*/, int fromR, int fromC) override {
            char sym = players_[current_turn()]->get_symbol();
            if (id_ == GameId::WordXO) {
                if (extraChar < 'A' || extraChar > 'Z') return false;
                return engine_->submit_move(bgf::Move<char>(r, c, extraChar));
            }
            if (id_ == GameId::FourByFourXO) {
                if (fromR < 0 || fromC < 0) return false;
                return engine_->submit_move(bgf::Move<char>(r, c, sym, fromR, fromC));
            }
            return engine_->submit_move(bgf::Move<char>(r, c, sym));
        }
    };

    class NumericalGameSession final : public TypedGameSession<int> {
    public:
        using TypedGameSession<int>::TypedGameSession;

        std::string player_symbol_label(int idx) const override {
            return (idx == 0) ? "Odd (1,3,5,7,9)" : "Even (2,4,6,8)";
        }

        std::vector<std::vector<std::string>> display_matrix() const override {
            auto mat = board_->get_display_matrix();
            int R = static_cast<int>(mat.size());
            int C = R > 0 ? static_cast<int>(mat[0].size()) : 0;
            std::vector<std::vector<std::string>> out(R, std::vector<std::string>(C));
            for (int r = 0; r < R; ++r) {
                for (int c = 0; c < C; ++c) {
                    if (mat[r][c] > 0) out[r][c] = std::to_string(mat[r][c]);
                }
            }
            return out;
        }

        std::vector<int> available_numbers() const override {
            bool used[10] = { false };
            const auto& mat = board_->get_board_matrix();
            for (const auto& row : mat) {
                for (int v : row) {
                    if (v >= 1 && v <= 9) used[v] = true;
                }
            }
            std::vector<int> avail;
            bool oddTurn = (current_turn() == 0);
            for (int n = 1; n <= 9; ++n) {
                if (!used[n] && ((oddTurn && (n % 2 == 1)) || (!oddTurn && (n % 2 == 0)))) {
                    avail.push_back(n);
                }
            }
            return avail;
        }

        std::pair<int, int> live_scores() const override { return { -1, -1 }; }

        bool submit_human_move(int r, int c, char /*extraChar*/, int extraInt, int /*fromR*/, int /*fromC*/) override {
            if (extraInt < 1 || extraInt > 9) return false;
            return engine_->submit_move(bgf::Move<int>(r, c, extraInt));
        }
    };

    // Factory helpers implemented here so GameFactory.cpp stays free of heavy template plumbing
    std::unique_ptr<IGameSession> make_char_session(
        GameId id,
        std::shared_ptr<bgf::Board<char>> board,
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players) {
        return std::make_unique<CharGameSession>(id, std::move(board), std::move(players));
    }

    std::unique_ptr<IGameSession> make_numerical_session(
        std::shared_ptr<bgf::Board<int>> board,
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players) {
        return std::make_unique<NumericalGameSession>(GameId::NumericalXO, std::move(board), std::move(players));
    }

    std::shared_ptr<bgf::Board<char>> make_misere_board_adapter() {
        return std::make_shared<MisereBoardAdapter>();
    }

} // namespace bv
