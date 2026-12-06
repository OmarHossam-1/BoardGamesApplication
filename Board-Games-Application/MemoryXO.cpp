#include "MemoryXO.h"
#include <iostream>

// ============================================================
// MemoryXOBoard Implementation
// ============================================================

// Constructor: initialize a 3x3 board with BLANK spaces
MemoryXOBoard::MemoryXOBoard() : bgf::Board<char>(3, 3, BLANK) {}

// Check if the given symbol has three in a row, column, or diagonal
bool MemoryXOBoard::has_three(char symbol) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)) {
            return true;
        }
    }

    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
        (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}

// Check whether the game has finished (win or full board)
bool MemoryXOBoard::game_finished() const {
    return has_three('X') || has_three('O') || n_moves == 9;
}

// Update the board with the player's move
bool MemoryXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Reject out-of-bounds coordinates or invalid symbols
    if (!in_bounds(x, y) || (sym != 'X' && sym != 'O'))
        return false;

    // If cell is already occupied, waste the turn without changing the board
    last_move_wasted = (board[x][y] != BLANK);
    if (last_move_wasted)
        return true;

    // Place symbol and increment move counter
    board[x][y] = sym;
    ++n_moves;
    return true;
}

// Check winning condition for the given player
bool MemoryXOBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

// Check draw condition (board is full and no one won)
bool MemoryXOBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return !has_three('X') && !has_three('O') && n_moves == 9;
}

// Hide symbols with '#' during the game, reveal actual board when finished
std::vector<std::vector<char>> MemoryXOBoard::get_display_matrix() const {
    if (game_finished())
        return board;

    std::vector<std::vector<char>> hidden(3, std::vector<char>(3, BLANK));
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] != BLANK)
                hidden[i][j] = '#';
        }
    }
    return hidden;
}

// Return all 9 cells so occupied cells can still be selected
std::vector<bgf::Move<char>> MemoryXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            moves.push_back(bgf::Move<char>(i, j, symbol));
        }
    }
    return moves;
}


// ============================================================
// MemoryXOConsoleUI Implementation
// ============================================================

// Constructor: set console cell width to 3
MemoryXOConsoleUI::MemoryXOConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Setup the two players (Human or Random/AI)
std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryXOConsoleUI::setup_players() {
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

// Read row and column input from a human player
std::optional<bgf::Move<char>> MemoryXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}