#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);

public:
    WordBoard(const std::string& dict_file = "dic.txt");

    bool has_valid_word() const;
    bool is_valid_word(const std::string& word) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordSmartAI : public bgf::Player<char> {
private:
    std::shared_ptr<WordBoard> board_ptr;

    int score_line(char a, char b, char c) const;
    int evaluate_board(const WordBoard& sim) const;

public:
    WordSmartAI(std::string name, char symbol, std::shared_ptr<WordBoard> b);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<WordBoard> board_ptr;

public:
    WordConsoleUI(std::shared_ptr<WordBoard> b = nullptr);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};