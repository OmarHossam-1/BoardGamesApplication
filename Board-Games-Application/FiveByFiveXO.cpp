#include "FiveByFiveXO.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, BLANK) {}

int FiveByFiveBoard::count_three(char symbol) const {
    int count = 0;

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (c + 2 < 5 &&
                board[r][c] == symbol && board[r][c + 1] == symbol && board[r][c + 2] == symbol) {
                ++count;
            }
            if (r + 2 < 5 &&
                board[r][c] == symbol && board[r + 1][c] == symbol && board[r + 2][c] == symbol) {
                ++count;
            }
            if (r + 2 < 5 && c + 2 < 5 &&
                board[r][c] == symbol && board[r + 1][c + 1] == symbol && board[r + 2][c + 2] == symbol) {
                ++count;
            }
            if (r + 2 < 5 && c - 2 >= 0 &&
                board[r][c] == symbol && board[r + 1][c - 1] == symbol && board[r + 2][c - 2] == symbol) {
                ++count;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (n_moves >= 24 || !in_bounds(x, y) || (sym != 'X' && sym != 'O'))
        return false;

    if (board[x][y] != BLANK)
        return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24)
        return false;

    char p = player.get_symbol();
    char opp = (p == 'X') ? 'O' : 'X';
    return count_three(p) > count_three(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24)
        return false;

    char p = player.get_symbol();
    char opp = (p == 'X') ? 'O' : 'X';
    return count_three(p) < count_three(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    if (n_moves < 24)
        return false;

    return count_three('X') == count_three('O');
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

FiveByFiveSmartAI::FiveByFiveSmartAI(std::string name, char symbol, std::shared_ptr<FiveByFiveBoard> b)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), board_ptr(b) {}

int FiveByFiveSmartAI::evaluate_board(const FiveByFiveBoard& b, char ai_sym, char opp_sym) const {
    return (b.count_three(ai_sym) - b.count_three(opp_sym)) * 10;
}

std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    if (!board_ptr) return std::nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    auto moves = board_ptr->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    bgf::Move<char> best_move = moves.front();
    int best_score = std::numeric_limits<int>::min();

    for (const auto& m : moves) {
        FiveByFiveBoard sim1 = *board_ptr;
        if (!sim1.update_board(m))
            continue;

        int score = evaluate_board(sim1, ai_sym, opp_sym);

        int dr = m.get_x() - 2;
        int dc = m.get_y() - 2;
        score += 4 - (dr * dr + dc * dc);

        auto opp_moves = sim1.get_valid_moves(opp_sym);
        if (!opp_moves.empty()) {
            int worst_reply = std::numeric_limits<int>::max();
            for (const auto& om : opp_moves) {
                FiveByFiveBoard sim2 = sim1;
                if (sim2.update_board(om)) {
                    int s = evaluate_board(sim2, ai_sym, opp_sym);
                    if (s < worst_reply)
                        worst_reply = s;
                }
            }
            score = worst_reply + (score / 4);
        }

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI(std::shared_ptr<FiveByFiveBoard> b)
    : bgf::ConsoleUI<char>(3), board_ptr(b) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        int choice;
        std::cout << labels[i] << " type (1 Human / 2 Random / 3 Smart AI): ";
        while (!(std::cin >> choice) || choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            std::cout << "Invalid choice. Enter 1, 2, or 3: ";
        }

        if (choice == 1)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else if (choice == 2)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        else
            players[i] = std::make_shared<FiveByFiveSmartAI>(name, symbols[i], board_ptr);
    }
    return players;
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-4): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}