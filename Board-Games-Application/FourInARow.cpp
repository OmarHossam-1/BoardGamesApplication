#include "FourInARow.h"
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::check_dir(int r, int c, int dr, int dc, char sym) const {
    for (int k = 0; k < 4; ++k) {
        int nr = r + k * dr;
        int nc = c + k * dc;
        if (!in_bounds(nr, nc) || board[nr][nc] != sym) {
            return false;
        }
    }
    return true;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    if (col < 0 || col >= columns) {
        return false;
    }

    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][col] == BLANK) {
            board[row][col] = sym;
            ++n_moves;
            return true;
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (check_dir(r, c, 0, 1, sym) ||
                check_dir(r, c, 1, 0, sym) ||
                check_dir(r, c, 1, 1, sym) ||
                check_dir(r, c, 1, -1, sym)) {
                return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int col = 0; col < columns; ++col) {
        for (int row = rows - 1; row >= 0; --row) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
                break;
            }
        }
    }

    return moves;
}

FourInARowSmartAI::FourInARowSmartAI(std::string name, char symbol, std::shared_ptr<FourInARowBoard> b)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), board_ptr(b) {
}

int FourInARowSmartAI::score_window(char c1, char c2, char c3, char c4, char ai_sym, char opp_sym) const {
    int ai_cnt = 0;
    int opp_cnt = 0;
    int empty_cnt = 0;
    char w[4] = { c1, c2, c3, c4 };

    for (int i = 0; i < 4; ++i) {
        if (w[i] == ai_sym) ++ai_cnt;
        else if (w[i] == opp_sym) ++opp_cnt;
        else ++empty_cnt;
    }

    if (ai_cnt == 4) return 10000;
    if (opp_cnt == 4) return -10000;

    int score = 0;
    if (ai_cnt == 3 && empty_cnt == 1) score += 100;
    else if (ai_cnt == 2 && empty_cnt == 2) score += 10;

    if (opp_cnt == 3 && empty_cnt == 1) score -= 120;

    return score;
}

int FourInARowSmartAI::evaluate_board(const FourInARowBoard& b, char ai_sym, char opp_sym) const {
    int score = 0;

    for (int r = 0; r < 6; ++r) {
        if (b.get_cell(r, 3) == ai_sym) score += 6;
    }

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c <= 3; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r, c + 1), b.get_cell(r, c + 2), b.get_cell(r, c + 3), ai_sym, opp_sym);
        }
    }

    for (int c = 0; c < 7; ++c) {
        for (int r = 0; r <= 2; ++r) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c), b.get_cell(r + 2, c), b.get_cell(r + 3, c), ai_sym, opp_sym);
        }
    }

    for (int r = 0; r <= 2; ++r) {
        for (int c = 0; c <= 3; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r + 1, c + 1), b.get_cell(r + 2, c + 2), b.get_cell(r + 3, c + 3), ai_sym, opp_sym);
        }
    }

    for (int r = 3; r < 6; ++r) {
        for (int c = 0; c <= 3; ++c) {
            score += score_window(b.get_cell(r, c), b.get_cell(r - 1, c + 1), b.get_cell(r - 2, c + 2), b.get_cell(r - 3, c + 3), ai_sym, opp_sym);
        }
    }

    return score;
}

std::optional<bgf::Move<char>> FourInARowSmartAI::choose_move() {
    if (!board_ptr) return std::nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = board_ptr->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    bgf::Move<char> best_move = moves.front();
    int best_score = std::numeric_limits<int>::min();

    bgf::Player<char> ai_player("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_player("OPP", opp_sym, bgf::PlayerType::HUMAN);

    for (const auto& m : moves) {
        FourInARowBoard sim1 = *board_ptr;
        if (!sim1.update_board(m)) {
            continue;
        }

        if (sim1.is_win(ai_player)) {
            return m;
        }

        int score = evaluate_board(sim1, ai_sym, opp_sym);

        auto opp_moves = sim1.get_valid_moves(opp_sym);
        if (!opp_moves.empty()) {
            int worst_for_ai = std::numeric_limits<int>::max();
            for (const auto& om : opp_moves) {
                FourInARowBoard sim2 = sim1;
                if (sim2.update_board(om)) {
                    if (sim2.is_win(opp_player)) {
                        worst_for_ai = -50000;
                        break;
                    }
                    int s = evaluate_board(sim2, ai_sym, opp_sym);
                    if (s < worst_for_ai) {
                        worst_for_ai = s;
                    }
                }
            }
            score = worst_for_ai + (score / 4);
        }

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}

FourInARowUI::FourInARowUI(std::shared_ptr<FourInARowBoard> b)
    : bgf::ConsoleUI<char>(6), board_ptr(b) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowUI::setup_players() {
    std::string name1 = prompt_player_name("Player X");
    int choice1;
    std::cout << "Player X type (1 Human / 2 Random / 3 Smart AI): ";
    while (!(std::cin >> choice1) || choice1 < 1 || choice1 > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }

    std::string name2 = prompt_player_name("Player O");
    int choice2;
    std::cout << "Player O type (1 Human / 2 Random / 3 Smart AI): ";
    while (!(std::cin >> choice2) || choice2 < 1 || choice2 > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }

    auto make_p = [this](const std::string& name, char sym, int c)
        -> std::shared_ptr<bgf::Player<char>> {
        if (c == 2) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        if (c == 3) {
            return std::make_shared<FourInARowSmartAI>(name, sym, board_ptr);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };

    return {
        make_p(name1, 'X', choice1),
        make_p(name2, 'O', choice2)
    };
}

std::optional<bgf::Move<char>> FourInARowUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid column. Enter a number from 0 to 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}