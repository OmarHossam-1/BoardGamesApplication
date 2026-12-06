#pragma once

#include "BoardGame_Framework.h"

class NumericalBoard :public bgf::Board<int>{
 private:
    bool used_numbers[10]={false};
 public:
    NumericalBoard();
    bool update_board(const bgf::Move<int> &move) override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_draw(const bgf::Player<int> &player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};