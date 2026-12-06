#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

class NumericalConsoleUI : public ConsoleUI<int> {
public:
    NumericalConsoleUI();

    array<shared_ptr<Player<int>>, 2>
    setup_players() override;

    optional<Move<int>>
    get_human_move(const Player<int>& player) override;
};
