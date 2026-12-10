#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// ============================================================
// WordBoard
// Word Tic-Tac-Toe Board (3x3, valid 3-letter word from dic.txt)
// ============================================================

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    // Store valid 3-letter words in uppercase
    std::unordered_set<std::string> dictionary;

    // Load words from dic.txt into dictionary
    void load_dictionary(const std::string& filename);

    // Check if any row, column, or diagonal forms a valid word
    bool has_valid_word() const;

public:
    // Constructor
    WordBoard(const std::string& dict_file = "dic.txt");

    // Place an uppercase letter in an empty cell
    bool update_board(const bgf::Move<char>& move) override;

    // Player wins if a valid 3-letter word is formed on the board
    bool is_win(const bgf::Player<char>& player) const override;

    // Draw if all 9 cells are filled with no valid word formed
    bool is_draw(const bgf::Player<char>& player) const override;

    // Return valid moves (empty cells with sample letters)
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


// ============================================================
// WordConsoleUI
// Console User Interface for Word Tic-Tac-Toe
// ============================================================

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    // Constructor
    WordConsoleUI();

    // Setup Player 1 and Player 2
    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    // Read row, column (0-2), and a letter from a human player
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};