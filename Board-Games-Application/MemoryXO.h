#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// MemoryXOBoard
// Memory Tic-Tac-Toe Board
// ============================================================

class MemoryXOBoard : public bgf::Board<char> {

private:

    static constexpr char BLANK = ' ';

    // Indicates whether the last move was wasted
    bool last_move_wasted = false;

    // Check if a player has three consecutive symbols
    bool has_three(char symbol) const;

    // Check whether the game has finished
    bool game_finished() const;


public:

    // Constructor
    MemoryXOBoard();

    // Update the board with the player's move
    bool update_board(const bgf::Move<char>& move) override;

    // Check winning condition
    bool is_win(const bgf::Player<char>& player) const override;

    // Check draw condition
    bool is_draw(const bgf::Player<char>& player) const override;

    // Hide symbols during the game
    // Reveal the actual board when the game finishes
    std::vector<std::vector<char>> get_display_matrix() const override;

    // Return all cells, including occupied cells
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Check whether the last move was wasted
    bool was_last_move_wasted() const {
        return last_move_wasted;
    }

};


// ============================================================
// MemoryXOConsoleUI
// Console User Interface
// ============================================================

class MemoryXOConsoleUI : public bgf::ConsoleUI<char> {

public:

    // Constructor
    MemoryXOConsoleUI();

    // Setup the two players
    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    // Get a move from a human player
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;

};
