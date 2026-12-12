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

FourInARowUI::FourInARowUI()
    : bgf::ConsoleUI<char>(6) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowUI::setup_players() {
    std::string name1 = prompt_player_name("Player X");
    bgf::PlayerType type1 = prompt_player_type("Player X");

    std::string name2 = prompt_player_name("Player O");
    bgf::PlayerType type2 = prompt_player_type("Player O");

    auto make_p = [](const std::string& name, char sym, bgf::PlayerType t)
        -> std::shared_ptr<bgf::Player<char>> {
        if (t == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };

    return {
        make_p(name1, 'X', type1),
        make_p(name2, 'O', type2)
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