#include "InfinityTicTacToe.h"
#include <iostream>
#include <limits>

InfinityBoard::InfinityBoard() : bgf::Board<char>(3, 3, ' ') {}

bool InfinityBoard::has_three_in_a_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym) return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym) return true;
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) return true;
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) return true;
    return false;
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(row, col) || board[row][col] != ' ') {
        return false;
    }

    board[row][col] = sym;
    move_history.push({ row, col });
    ++n_moves;

    if (n_moves > 6 && !move_history.empty()) {
        auto oldest = move_history.front();
        move_history.pop();
        board[oldest.first][oldest.second] = ' ';
    }

    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (board[row][col] == ' ') {
                moves.emplace_back(row, col, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

InfinityConsoleUI::InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::string labels[2] = { "Player X", "Player O" };
    char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
        else {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0 to 2): ";
    while (!(std::cin >> row >> col) || row < 0 || row > 2 || col < 0 || col > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}