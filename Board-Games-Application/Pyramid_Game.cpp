#include "Pyramid_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;

const char EMPTY = '.';
const char INVALID = ' ';



PyramidBoard::PyramidBoard() : Board<char>(3, 5, INVALID) {
for (int r = 0; r < 3; r++) {
for (int c = 0; c < 5; c++) {
if (is_valid_cell(r, c)) {
board[r][c] = EMPTY;
}
}
}
}

bool PyramidBoard::is_valid_cell(int x, int y) const {
return in_bounds(x, y) && (y >= 2 - x) && (y <= 2 + x);
}

bool PyramidBoard::update_board(const Move<char>& move) {
int x = move.get_x();
int y = move.get_y();

if (!is_valid_cell(x, y) || board[x][y] != EMPTY) return false;

board[x][y] = move.get_symbol();
n_moves++;
return true;
}

bool PyramidBoard::undo_move(const Move<char>& move) {
int x = move.get_x();
int y = move.get_y();

if (!is_valid_cell(x, y) || board[x][y] == EMPTY) return false;

board[x][y] = EMPTY;
n_moves--;
return true;
}

bool PyramidBoard::has_three_in_a_row(char s) const {
if (board[0][2] == s && board[1][2] == s && board[2][2] == s) return true;
if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
if (board[0][2] == s && board[1][3] == s && board[2][4] == s) return true;
if (board[1][1] == s && board[1][2] == s && board[1][3] == s) return true;

for (int c = 0; c <= 2; c++) {
    if (board[2][c] == s && board[2][c + 1] == s && board[2][c + 2] == s) return true;
}
return false;
}

bool PyramidBoard::is_win(const Player<char>& player) const {
return has_three_in_a_row(player.get_symbol());
}

bool PyramidBoard::is_draw(const Player<char>& player) const {
return (n_moves == 9) && !is_win(player);
}

vector<Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
vector<Move<char>> moves;
for (int r = 0; r < 3; r++) {
for (int c = 0; c < 5; c++) {
if (is_valid_cell(r, c) && board[r][c] == EMPTY) {
moves.push_back(Move<char>(r, c, symbol));
}
}
}
return moves;
}

unique_ptr<Board<char>> PyramidBoard::clone() const {
return make_unique<PyramidBoard>(*this);
}



PyramidAIPlayer::PyramidAIPlayer(string name, char symbol)
: Player<char>(name, symbol, PlayerType::AI) {}

int PyramidAIPlayer::minimax(PyramidBoard& board, int depth, int alpha, int beta,
bool is_maximizing, char ai_sym, char opp_sym) {
if (board.has_three_in_a_row(ai_sym)) return 100 - depth;
if (board.has_three_in_a_row(opp_sym)) return -100 + depth;

char current_sym = is_maximizing ? ai_sym : opp_sym;
vector<Move<char>> moves = board.get_valid_moves(current_sym);
if (moves.empty()) return 0;

if (is_maximizing) {
    int best = -1000;
    for (const auto& m : moves) {
        board.update_board(m);
        best = max(best, minimax(board, depth + 1, alpha, beta, false, ai_sym, opp_sym));
        board.undo_move(m);
        alpha = max(alpha, best);
        if (beta <= alpha) break;
    }
    return best;
} else {
    int best = 1000;
    for (const auto& m : moves) {
        board.update_board(m);
        best = min(best, minimax(board, depth + 1, alpha, beta, true, ai_sym, opp_sym));
        board.undo_move(m);
        beta = min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}
}

optional<Move<char>> PyramidAIPlayer::choose_move() {
const Board<char>* b = get_board_ptr();
if (!b) return nullopt;

auto cloned = b->clone();
auto* board = static_cast<PyramidBoard*>(cloned.get());

char opp_sym = (symbol == 'X') ? 'O' : 'X';
vector<Move<char>> moves = board->get_valid_moves(symbol);
if (moves.empty()) return nullopt;

int best_score = -1000;
Move<char> best_move = moves[0];

for (const auto& m : moves) {
    board->update_board(m);
    int score = minimax(*board, 0, -1000, 1000, false, symbol, opp_sym);
    board->undo_move(m);

    if (score > best_score) {
        best_score = score;
        best_move = m;
    }
}
return best_move;
}



PyramidConsoleUI::PyramidConsoleUI() : ConsoleUI<char>(3) {}
void PyramidConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
cout << "\n     0   1   2   3   4\n";
for (int r = 0; r < 3; r++) {
cout << r << "  ";
for (int c = 0; c < 5; c++) {
if (c >= 2 - r && c <= 2 + r) {
cout << "[" << matrix[r][c] << "] ";
} else {
cout << "    ";
}
}
cout << "\n";
}
cout << endl;
}

array<shared_ptr<Player<char>>, 2> PyramidConsoleUI::setup_players() {
array<shared_ptr<Player<char>>, 2> players;
char symbols[2] = { 'X', 'O' };

for (int i = 0; i < 2; i++) {
    string label = "Player " + to_string(i + 1) + " (" + string(1, symbols[i]) + ")";
    string name = prompt_player_name(label);
    PlayerType type = prompt_player_type(label);

    if (type == PlayerType::HUMAN) {
        players[i] = make_shared<Player<char>>(name, symbols[i], type);
    } else if (type == PlayerType::RANDOM) {
        players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
    } else {
        players[i] = make_shared<PyramidAIPlayer>(name, symbols[i]);
    }
}
return players;
}

optional<Move<char>> PyramidConsoleUI::get_human_move(const Player<char>& player) {
int x, y;
cout << player.get_name() << " (" << player.get_symbol() << "), enter row and col: ";

if (!(cin >> x >> y)) {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return nullopt;
}
return Move<char>(x, y, player.get_symbol());
}