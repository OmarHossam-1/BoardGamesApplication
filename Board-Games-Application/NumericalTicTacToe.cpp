#include "NumericalTicTacToe.h"
#include <iostream>
#include <limits>
#include <string>

NumericalConsoleUI::NumericalConsoleUI()
    : ConsoleUI<int>(3) {}

array<shared_ptr<Player<int>>, 2>
NumericalConsoleUI::setup_players() {
    array<shared_ptr<Player<int>>, 2> players;

    string name1 = prompt_player_name("Player 1 (Odd numbers)");
    PlayerType type1 = prompt_player_type("Player 1");

    if (type1 == PlayerType::RANDOM) {
        players[0] = make_shared<RandomPlayer<int>>(name1, 1);
    } else {
        players[0] = make_shared<Player<int>>(name1, 1, PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2 (Even numbers)");
    PlayerType type2 = prompt_player_type("Player 2");

    if (type2 == PlayerType::RANDOM) {
        players[1] = make_shared<RandomPlayer<int>>(name2, 2);
    } else {
        players[1] = make_shared<Player<int>>(name2, 2, PlayerType::HUMAN);
    }

    return players;
}

optional<Move<int>>
NumericalConsoleUI::get_human_move(const Player<int>& player) {
    int x, y, num;

    if (player.get_symbol() == 1) {
        cout << player.get_name()
             << " (Odd: 1, 3, 5, 7, 9) - Enter row, col, number: ";
    } else {
        cout << player.get_name()
             << " (Even: 2, 4, 6, 8) - Enter row, col, number: ";
    }

    if (!(cin >> x >> y >> num)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    bool is_odd_player = (player.get_symbol() == 1);
    bool is_odd_number = (num % 2 == 1);

    if (num < 1 || num > 9 || is_odd_player != is_odd_number) {
        return nullopt;
    }

    return Move<int>(x, y, num);
}
