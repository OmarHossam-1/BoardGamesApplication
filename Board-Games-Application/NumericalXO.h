#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace bgf;

// ============================================================
// NumericalBoard
// Numerical Tic-Tac-Toe Board (3x3, sum to 15)
// ============================================================

class NumericalBoard : public bgf::Board<int> {
private:
    // Track which numbers from 1 to 9 have already been played
    bool used_numbers[10] = { false };

public:
    // Constructor
    NumericalBoard();

    // Validate and apply the player's move
    bool update_board(const bgf::Move<int>& move) override;

    // Check if any row, column, or diagonal sums to 15
    bool is_win(const bgf::Player<int>& player) const override;

    // Check draw condition (all 9 cells filled without a winner)
    bool is_draw(const bgf::Player<int>& player) const override;

    // Return all valid moves for the current turn
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};


// ============================================================
// NumericalConsoleUI
// Console User Interface for Numerical Tic-Tac-Toe
// ============================================================

class NumericalConsoleUI : public ConsoleUI<int> {
public:
    // Constructor
    NumericalConsoleUI();

    // Setup Player 1 (odd numbers) and Player 2 (even numbers)
    array<shared_ptr<Player<int>>, 2>
        setup_players() override;

    // Get row, column, and number from a human player
    optional<Move<int>>
        get_human_move(const Player<int>& player) override;
};