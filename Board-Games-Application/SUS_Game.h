#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUS_Board : public bgf::Board<char> {
private:
    int scores[2] = { 0, 0 };
    bool countedLines[8] = {};

    int get_player_index(char symbol) const;
    bool is_SUS(int x1, int y1, int x2, int y2, int x3, int y3) const;
    void check_lines(char symbol);

public:
    SUS_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
    void display_scores() const;
};

class SUS_Player : public bgf::Player<char> {
public:
    SUS_Player(std::string name, char symbol, bgf::PlayerType type);
};

class SUS_SmartAI : public SUS_Player {
private:
    std::shared_ptr<SUS_Board> board_ptr;

    int evaluate_board(const SUS_Board& b, char ai_sym, char opp_sym) const;

public:
    SUS_SmartAI(std::string name, char symbol, std::shared_ptr<SUS_Board> b);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUS_UI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<SUS_Board> board_ptr;

public:
    SUS_UI(std::shared_ptr<SUS_Board> b = nullptr);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};