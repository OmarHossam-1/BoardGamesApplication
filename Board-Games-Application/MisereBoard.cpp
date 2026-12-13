#include "MisereBoard.h"
#include <iostream>
#include <limits>
using namespace std;
using namespace bgf;
MisereBoard::MisereBoard() :Board<char>(3, 3, ' ') {}

bool MisereBoard::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    board[x][y] = sym;
    n_moves++;
    return true;
}

bool MisereBoard::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    board[x][y] = ' ';
    n_moves--;
    return true;

}

unique_ptr<Board<char>> MisereBoard::clone() const {
    return make_unique<MisereBoard>(*this);
}

bool MisereBoard::is_lose(const Player<char>& player) const {

    char sym = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym)return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)return true;

    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym)return true;

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym)return true;

    return false;
}

bool MisereBoard::is_draw(const Player<char>& player) const {
    return (n_moves == 9 && !is_lose(player));
}

vector<Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            if (board[x][y] == ' ') {
                moves.push_back(Move<char>(x, y, symbol));
            }
        }
    }
    return moves;
}

MisereConsoleUI::MisereConsoleUI() :ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> MisereConsoleUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    string Labels[2] = { "Player X","Player O" };
    char Symbols[2] = { 'X','O' };
    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(Labels[i]);
        PlayerType type = prompt_player_type(Labels[i]);

        if (type == PlayerType::HUMAN) {
            players[i] = make_shared<Player<char>>(name, Symbols[i], PlayerType::HUMAN);
        }
        else {
            players[i] = make_shared<RandomPlayer<char>>(name, Symbols[i]);
        }

    }
    return players;
}


optional<Move<char> > MisereConsoleUI::get_human_move(const Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 2): ";
    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Ivalid input. Please enter two numbers between 0 and 2: ";

    }
    return Move<char>(x, y, player.get_symbol());
}

// ==================== Smart AI (Minimax) ====================//

MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol) :Player<char>(name, symbol, PlayerType::AI) {}

char MisereMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int MisereMinimaxPlayer::minimax(Board<char>& b, int depth, bool is_ai_turn) const {
    Player<char> ai(name, symbol, PlayerType::AI);
    Player<char> opp("Opp", opponent_symbol(), PlayerType::HUMAN);

    if (b.is_lose(ai))  return depth - 10;
    if (b.is_lose(opp)) return 10 - depth;
    if (b.is_draw(ai))  return 0;

    if (is_ai_turn) {
        int best = -1000;
        for (auto m : b.get_valid_moves(symbol)) {
            b.update_board(m);
            best = max(best, minimax(b, depth + 1, false));
            b.undo_move(m);
        }
        return best;
    }
    else {
        int best = 1000;
        for (auto m : b.get_valid_moves(opponent_symbol())) {
            b.update_board(m);
            best = min(best, minimax(b, depth + 1, true));
            b.undo_move(m);
        }
        return best;
    }
}

optional<Move<char>> MisereMinimaxPlayer::choose_move() {
    auto b = get_board_ptr()->clone();
    int best_score = -1000;
    Move<char> best_move(0, 0, symbol);

    for (auto m : b->get_valid_moves(symbol)) {
        b->update_board(m);
        int score = minimax(*b, 0, false);
        b->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}