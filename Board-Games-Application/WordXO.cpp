#include "WordXO.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

WordBoard::WordBoard(const std::string& dict_file) : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary(dict_file);
}

void WordBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    std::string word;

    while (file >> word) {
        if (word.size() == 3) {
            for (char& ch : word) {
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            dictionary.insert(word);
        }
    }
}

bool WordBoard::is_valid_word(const std::string& word) const {
    return dictionary.count(word) > 0;
}

bool WordBoard::has_valid_word() const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK) {
            std::string row_word = { board[i][0], board[i][1], board[i][2] };
            if (dictionary.count(row_word))
                return true;
        }
        if (board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK) {
            std::string col_word = { board[0][i], board[1][i], board[2][i] };
            if (dictionary.count(col_word))
                return true;
        }
    }

    if (board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK) {
        std::string diag1 = { board[0][0], board[1][1], board[2][2] };
        if (dictionary.count(diag1))
            return true;
    }

    if (board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK) {
        std::string diag2 = { board[0][2], board[1][1], board[2][0] };
        if (dictionary.count(diag2))
            return true;
    }

    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    if (letter < 'A' || letter > 'Z')
        return false;

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return has_valid_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && !has_valid_word();
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    (void)symbol;
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(r, c, ch);
                }
            }
        }
    }
    return moves;
}

WordSmartAI::WordSmartAI(std::string name, char symbol, std::shared_ptr<WordBoard> b)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), board_ptr(b) {}

int WordSmartAI::score_line(char a, char b, char c) const {
    int filled = (a != ' ') + (b != ' ') + (c != ' ');
    if (filled == 3) {
        std::string w = { a, b, c };
        return board_ptr->is_valid_word(w) ? 1000 : -5;
    }
    if (filled == 2) {
        return 4;
    }
    if (filled == 1) {
        return 1;
    }
    return 0;
}

int WordSmartAI::evaluate_board(const WordBoard& sim) const {
    int total = 0;

    for (int i = 0; i < 3; ++i) {
        total += score_line(sim.get_cell(i, 0), sim.get_cell(i, 1), sim.get_cell(i, 2));
        total += score_line(sim.get_cell(0, i), sim.get_cell(1, i), sim.get_cell(2, i));
    }
    total += score_line(sim.get_cell(0, 0), sim.get_cell(1, 1), sim.get_cell(2, 2));
    total += score_line(sim.get_cell(0, 2), sim.get_cell(1, 1), sim.get_cell(2, 0));

    return total;
}

std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    if (!board_ptr) return std::nullopt;

    const std::string candidates = "EAROTILNSCDMPHGUBFYWKVXZQJ";
    bgf::Move<char> best_move(0, 0, 'E');
    int best_score = std::numeric_limits<int>::min();

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            for (char ch : candidates) {
                WordBoard sim = *board_ptr;
                bgf::Move<char> m(r, c, ch);
                if (!sim.update_board(m)) {
                    break;
                }

                if (sim.has_valid_word()) {
                    return m;
                }

                int score = evaluate_board(sim);
                if (r == 1 && c == 1) {
                    score += 2;
                }

                if (score > best_score) {
                    best_score = score;
                    best_move = m;
                }
            }
        }
    }

    return best_move;
}

WordConsoleUI::WordConsoleUI(std::shared_ptr<WordBoard> b)
    : bgf::ConsoleUI<char>(3), board_ptr(b) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        int choice;
        std::cout << labels[i] << " type (1 Human / 2 Random / 3 Smart AI): ";
        while (!(std::cin >> choice) || choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            std::cout << "Invalid choice. Enter 1, 2, or 3: ";
        }

        if (choice == 1)
            players[i] = std::make_shared<bgf::Player<char>>(name, 'A', bgf::PlayerType::HUMAN);
        else if (choice == 2)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, 'A');
        else
            players[i] = std::make_shared<WordSmartAI>(name, 'A', board_ptr);
    }
    return players;
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;

    std::cout << player.get_name() << ", enter row, col (0-2), and letter (A-Z): ";
    if (!(std::cin >> x >> y >> letter)) {
        std::cin.clear();
        std::cin.ignore(1000, '\n');
        return std::nullopt;
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    if (letter < 'A' || letter > 'Z')
        return std::nullopt;

    return bgf::Move<char>(x, y, letter);
}