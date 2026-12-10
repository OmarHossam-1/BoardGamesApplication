#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ============================================================
// FiveByFiveBoard
// 5x5 Tic-Tac-Toe Board (24 moves, most 3-in-a-row wins)
// ============================================================

class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    // Count how many 3-in-a-row sequences the given symbol has
    int count_three(char symbol) const;

public:
    // Constructor
    FiveByFiveBoard();

    // Place symbol in an empty cell within bounds
    bool update_board(const bgf::Move<char>& move) override;

    // Player wins if they have more 3-in-a-row sequences after 24 moves
    bool is_win(const bgf::Player<char>& player) const override;

    // Player loses if opponent has more 3-in-a-row sequences after 24 moves
    bool is_lose(const bgf::Player<char>& player) const override;

    // Draw if 24 moves are played and both players have equal sequences
    bool is_draw(const bgf::Player<char>& player) const override;

    // Return all empty cells as valid moves
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


// ============================================================
// FiveByFiveConsoleUI
// Console User Interface for 5x5 Tic-Tac-Toe
// ============================================================

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    // Constructor
    FiveByFiveConsoleUI();

    // Setup Player 1 (X) and Player 2 (O)
    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    // Read row and column (0-4) from a human player
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};