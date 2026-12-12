#include "NumericalXO.h"
#include <iostream>
#include <limits>
#include <string>

// Constructor: initialize a 3x3 board and mark numbers 0-9 as unused
NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; i++) {
        used_numbers[i] = false;
    }
}

// Validate and apply the player's move on the board
bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // Check bounds and ensure target cell is empty
    if (!in_bounds(x, y) || board[x][y] != 0) {
        return false;
    }

    // Check number range (1-9) and ensure it has not been used yet
    if (num < 1 || num > 9 || used_numbers[num]) {
        return false;
    }

    // Odd turns (even n_moves) require odd numbers; even turns require even numbers
    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && (num % 2 == 0)) {
        return false;
    }
    if (!is_odd_turn && (num % 2 != 0)) {
        return false;
    }

    // Apply move and mark number as used
    board[x][y] = num;
    used_numbers[num] = true;
    n_moves++;
    return true;
}

// Check if any row, column, or diagonal sums to 15
bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    (void)player; // Avoid unused parameter warning

    // Check all rows and columns
    for (int i = 0; i < 3; i++) {
        if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0) {
            if (board[i][0] + board[i][1] + board[i][2] == 15) {
                return true;
            }
        }
        if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0) {
            if (board[0][i] + board[1][i] + board[2][i] == 15) {
                return true;
            }
        }
    }

    // Check main diagonal
    if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0) {
        if (board[0][0] + board[1][1] + board[2][2] == 15) {
            return true;
        }
    }

    // Check anti-diagonal
    if (board[2][0] != 0 && board[1][1] != 0 && board[0][2] != 0) {
        if (board[2][0] + board[1][1] + board[0][2] == 15) {
            return true;
        }
    }

    // No winning line found
    return false;
}

// Check draw condition: board is full with no winner
bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    (void)player; // Avoid unused parameter warning
    return (n_moves == 9 && !is_win(player));
}

// Return all valid moves for the current turn and empty cells
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    (void)symbol; // Avoid unused parameter warning
    std::vector<bgf::Move<int>> moves;
    bool is_odd_turn = (n_moves % 2 == 0);

    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            if (board[x][y] == 0) {
                for (int num = 1; num <= 9; num++) {
                    if (!used_numbers[num]) {
                        if ((is_odd_turn && (num % 2 != 0)) || (!is_odd_turn && (num % 2 == 0))) {
                            moves.push_back(bgf::Move<int>(x, y, num));
                        }
                    }
                }
            }
        }
    }
    return moves;
}

// Constructor: set console cell width to 3
NumericalConsoleUI::NumericalConsoleUI()
    : ConsoleUI<int>(3) {}

// Configure Player 1 (odd numbers) and Player 2 (even numbers)
array<shared_ptr<Player<int>>, 2>
NumericalConsoleUI::setup_players() {
    array<shared_ptr<Player<int>>, 2> players;

    string name1 = prompt_player_name("Player 1 (Odd numbers)");
    PlayerType type1 = prompt_player_type("Player 1");

    if (type1 == PlayerType::RANDOM) {
        players[0] = make_shared<RandomPlayer<int>>(name1, 1);
    }
    else {
        players[0] = make_shared<Player<int>>(name1, 1, PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2 (Even numbers)");
    PlayerType type2 = prompt_player_type("Player 2");

    if (type2 == PlayerType::RANDOM) {
        players[1] = make_shared<RandomPlayer<int>>(name2, 2);
    }
    else {
        players[1] = make_shared<Player<int>>(name2, 2, PlayerType::HUMAN);
    }

    return players;
}

// Read row, column, and number from a human player
optional<Move<int>>
NumericalConsoleUI::get_human_move(const Player<int>& player) {
    int x, y, num;

    if (player.get_symbol() == 1) {
        cout << player.get_name()
            << " (Odd: 1, 3, 5, 7, 9) - Enter row, col, number: ";
    }
    else {
        cout << player.get_name()
            << " (Even: 2, 4, 6, 8) - Enter row, col, number: ";
    }

    if (!(cin >> x >> y >> num)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    bool is_odd_player = (player.get_symbol() == 1);
    bool is_odd_number = (num % 2 == 1);

    if (num < 1 || num > 9 || is_odd_player != is_odd_number) {
        return nullopt;
    }

    return Move<int>(x, y, num);
}