#include "WordXO.h"
#include <cctype>
#include <fstream>
#include <iostream>

// Constructor: initialize 3x3 board and load dictionary words
WordBoard::WordBoard(const std::string& dict_file) : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary(dict_file);
}

// Read 3-letter words from file and normalize them to uppercase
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

// Check all 3 rows, 3 columns, and 2 diagonals for a valid word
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

// Validate and place an English letter on an empty cell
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

// Check if a valid 3-letter word exists on the board
bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return has_valid_word();
}

// Check draw condition: 9 moves played with no valid word formed
bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && !has_valid_word();
}

// Return valid moves for empty cells using letters A-Z
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    (void)symbol;
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.push_back(bgf::Move<char>(r, c, ch));
                }
            }
        }
    }
    return moves;
}

// Constructor: set console cell width to 3
WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3) {}

// Setup Player 1 and Player 2
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    std::string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, 'A', type);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, 'A');
    }
    return players;
}

// Read row, column (0-2), and a letter from a human player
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