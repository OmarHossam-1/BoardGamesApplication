#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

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


class NumericalConsoleUI : public ConsoleUI<int> {
public:
    NumericalConsoleUI();

    array<shared_ptr<Player<int>>, 2>
    setup_players() override;

    optional<Move<int>>
    get_human_move(const Player<int>& player) override;
};
