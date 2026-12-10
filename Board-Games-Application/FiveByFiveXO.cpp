#include "FiveByFiveXO.h"
#include <iostream>

// Constructor: initialize a 5x5 board with BLANK spaces
FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, BLANK) {}

// Count all 3-in-a-row sequences (horizontal, vertical, diagonal)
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

// Validate and apply move on an empty cell before reaching 24 moves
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

// Check if the given player wins after 24 moves
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24)
        return false;

    char p = player.get_symbol();
    char opp = (p == 'X') ? 'O' : 'X';
    return count_three(p) > count_three(opp);
}

// Check if the given player loses after 24 moves
bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24)
        return false;

    char p = player.get_symbol();
    char opp = (p == 'X') ? 'O' : 'X';
    return count_three(p) < count_three(opp);
}

// Check if the game ends in a draw after 24 moves
bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    if (n_moves < 24)
        return false;

    return count_three('X') == count_three('O');
}

// Return all empty cells as valid moves
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] == BLANK) {
                moves.push_back(bgf::Move<char>(r, c, symbol));
            }
        }
    }
    return moves;
}

// Constructor: set console cell width to 3
FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Setup Player 1 (X) and Player 2 (O)
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], type);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
    }
    return players;
}

// Read row and column (0-4) from a human player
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