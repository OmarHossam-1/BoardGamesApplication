#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>
#include <string>
#include <optional>
class DiamondBoard:public bgf::Board<char>{
public:
    DiamondBoard();
    bool is_inside_diamond(int r, int c) const;
    bool undo_move(const bgf::Move<char> &move) override;
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win (const bgf::Player<char> &player)const override;
    bool is_draw(const bgf::Player<char> &player)const override;
    std::unique_ptr<bgf::Board<char>> clone()const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol)const override;


};

class DiamondUI:public bgf::ConsoleUI<char> {
    public:
    DiamondUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players()override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};

class DiamondMinimaxPlayer:public bgf::Player<char> {
    private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& b, int depth, bool is_ai_turn) const;

    public:
    DiamondMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() ;
};
