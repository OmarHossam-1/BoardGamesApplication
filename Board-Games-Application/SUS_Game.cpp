#include "SUS_Game.h"
#include <cctype>
#include <iostream>

SUS_Board::SUS_Board() : bgf::Board<char>(3, 3, '.') {}

int SUS_Board::get_player_index(char symbol) const {
    return (symbol == 'S') ? 0 : 1;
}

bool SUS_Board::is_SUS(int x1, int y1, int x2, int y2, int x3, int y3) const {
    return board[x1][y1] == 'S' &&
        board[x2][y2] == 'U' &&
        board[x3][y3] == 'S';
}

void SUS_Board::check_lines(char symbol) {
    int idx = get_player_index(symbol);

    for (int i = 0; i < 3; i++) {
        if (!countedLines[i] && is_SUS(i, 0, i, 1, i, 2)) {
            scores[idx]++;
            countedLines[i] = true;
        }
        if (!countedLines[3 + i] && is_SUS(0, i, 1, i, 2, i)) {
            scores[idx]++;
            countedLines[3 + i] = true;
        }
    }

    if (!countedLines[6] && is_SUS(0, 0, 1, 1, 2, 2)) {
        scores[idx]++;
        countedLines[6] = true;
    }

    if (!countedLines[7] && is_SUS(0, 2, 1, 1, 2, 0)) {
        scores[idx]++;
        countedLines[7] = true;
    }
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != '.')
        return false;

    if (symbol != 'S' && symbol != 'U')
        return false;

    board[x][y] = symbol;
    n_moves++;
    check_lines(symbol);
    return true;
}

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 9)
        return false;

    int idx = get_player_index(player.get_symbol());
    return scores[idx] > scores[1 - idx];
}

bool SUS_Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 9)
        return false;

    int idx = get_player_index(player.get_symbol());
    return scores[idx] < scores[1 - idx];
}

bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && scores[0] == scores[1];
}

std::vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == '.')
                moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

int SUS_Board::get_score(char symbol) const {
    return scores[get_player_index(symbol)];
}

void SUS_Board::display_scores() const {
    std::cout << "\n========== SUS SCORES ==========\n";
    std::cout << "Player S score: " << scores[0] << '\n';
    std::cout << "Player U score: " << scores[1] << '\n';
}

SUS_Player::SUS_Player(std::string name, char symbol, bgf::PlayerType type)
    : bgf::Player<char>(name, symbol, type) {}

SUS_UI::SUS_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUS_UI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    std::string name1, name2;
    char symbol1, symbol2;
    int type1, type2;

    std::cout << "========== SUS GAME ==========\n";

    std::cout << "Player 1 name: ";
    std::getline(std::cin >> std::ws, name1);

    std::cout << "Choose your symbol (S/U): ";
    std::cin >> symbol1;
    symbol1 = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol1)));

    while (symbol1 != 'S' && symbol1 != 'U') {
        std::cout << "Invalid symbol. Choose S or U: ";
        std::cin >> symbol1;
        symbol1 = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol1)));
    }

    symbol2 = (symbol1 == 'S') ? 'U' : 'S';

    std::cout << "Player 2 name: ";
    std::getline(std::cin >> std::ws, name2);
    std::cout << name2 << " will use " << symbol2 << '\n';

    std::cout << "\nPlayer 1 type (1 Human / 2 Random): ";
    std::cin >> type1;
    while (type1 != 1 && type1 != 2) {
        std::cout << "Invalid choice. Enter 1 or 2: ";
        std::cin >> type1;
    }

    std::cout << "Player 2 type (1 Human / 2 Random): ";
    std::cin >> type2;
    while (type2 != 1 && type2 != 2) {
        std::cout << "Invalid choice. Enter 1 or 2: ";
        std::cin >> type2;
    }

    auto to_type = [](int c) {
        return (c == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
        };

    players[0] = std::make_shared<SUS_Player>(name1, symbol1, to_type(type1));
    players[1] = std::make_shared<SUS_Player>(name2, symbol2, to_type(type2));

    return players;
}

std::optional<bgf::Move<char>> SUS_UI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") turn\n";
    std::cout << "Enter row and column: ";
    std::cin >> x >> y;
    return bgf::Move<char>(x, y, player.get_symbol());
}