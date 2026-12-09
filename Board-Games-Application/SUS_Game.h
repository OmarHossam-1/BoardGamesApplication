#pragma once


#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <vector>
#include <iostream>
#include <string>

class SUS_Board : public bgf::Board<char> {
private:
    int scores[2] = {0, 0};

    // Stores whether each of the 8 lines has already been counted.
    bool countedLines[8] = {};

    int get_player_index(char symbol) const {
        return (symbol == 'S') ? 0 : 1;
    }

    bool is_SUS(int x1, int y1,
                int x2, int y2,
                int x3, int y3) const {
        return board[x1][y1] == 'S' &&
               board[x2][y2] == 'U' &&
               board[x3][y3] == 'S';
    }

    void check_lines(int x, int y, char symbol) {
        // 3 Rows
        for (int i = 0; i < 3; i++) {
            if (!countedLines[i] &&
                is_SUS(i, 0, i, 1, i, 2)) {

                scores[get_player_index(symbol)]++;
                countedLines[i] = true;
            }
        }

        // 3 Columns
        for (int j = 0; j < 3; j++) {
            int index = 3 + j;

            if (!countedLines[index] &&
                is_SUS(0, j, 1, j, 2, j)) {

                scores[get_player_index(symbol)]++;
                countedLines[index] = true;
            }
        }

        // Main diagonal
        if (!countedLines[6] &&
            is_SUS(0, 0, 1, 1, 2, 2)) {

            scores[get_player_index(symbol)]++;
            countedLines[6] = true;
        }

        // Secondary diagonal
        if (!countedLines[7] &&
            is_SUS(0, 2, 1, 1, 2, 0)) {

            scores[get_player_index(symbol)]++;
            countedLines[7] = true;
        }
    }

public:
    SUS_Board() : bgf::Board<char>(3, 3, '.') {}

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char symbol = move.get_symbol();

        if (!in_bounds(x, y))
            return false;

        if (board[x][y] != '.')
            return false;

        if (symbol != 'S' && symbol != 'U')
            return false;

        board[x][y] = symbol;
        n_moves++;

        check_lines(x, y, symbol);

        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        if (n_moves != 9)
            return false;

        int index = get_player_index(player.get_symbol());

        return scores[index] > scores[1 - index];
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        if (n_moves != 9)
            return false;

        int index = get_player_index(player.get_symbol());

        return scores[index] < scores[1 - index];
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return n_moves == 9 && scores[0] == scores[1];
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == '.') {
                    moves.emplace_back(i, j, symbol);
                }
            }
        }

        return moves;
    }

    int get_score(char symbol) const {
        return scores[get_player_index(symbol)];
    }

    void display_scores() const {
        std::cout << "\nPlayer S score: " << scores[0] << '\n';
        std::cout << "Player U score: " << scores[1] << '\n';
    }
};


class SUS_Player : public bgf::Player<char> {
public:
    SUS_Player(std::string name, char symbol, bgf::PlayerType type)
        : bgf::Player<char>(name, symbol, type) {}
};


class SUS_UI : public bgf::ConsoleUI<char> {
public:
    SUS_UI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
    setup_players() override {

        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

        std::string name1, name2;
        char symbol1, symbol2;
        int type1, type2;

        std::cout << "========== SUS GAME ==========\n";

        std::cout << "Player 1 name: ";
        std::getline(std::cin >> std::ws, name1);

        std::cout << "Choose your symbol (S/U): ";
        std::cin >> symbol1;

        while (symbol1 != 'S' && symbol1 != 'U') {
            std::cout << "Choose S or U: ";
            std::cin >> symbol1;
        }

        symbol2 = (symbol1 == 'S') ? 'U' : 'S';

        std::cout << "Player 2 name: ";
        std::getline(std::cin >> std::ws, name2);

        std::cout << name2 << " will use " << symbol2 << '\n';

        std::cout << "\nPlayer 1 type (1 Human / 2 Random): ";
        std::cin >> type1;

        std::cout << "Player 2 type (1 Human / 2 Random): ";
        std::cin >> type2;

        auto get_type = [](int choice) {
            return choice == 2
                ? bgf::PlayerType::RANDOM
                : bgf::PlayerType::HUMAN;
        };

        players[0] = std::make_shared<SUS_Player>(
            name1, symbol1, get_type(type1));

        players[1] = std::make_shared<SUS_Player>(
            name2, symbol2, get_type(type2));

        return players;
    }

    std::optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char>& player) override {

        int x, y;

        std::cout << "\n" << player.get_name()
                  << " (" << player.get_symbol() << ") turn\n";

        std::cout << "Enter row and column: ";
        std::cin >> x >> y;

        return bgf::Move<char>(x, y, player.get_symbol());
    }
};
