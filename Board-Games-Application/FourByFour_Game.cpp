#include "FourByFour_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace std;
using namespace bgf;

const char EMPTY = '.';
const int MAX_MOVES = 100;


FourByFourBoard::FourByFourBoard() : Board<char>(4, 4, EMPTY) {
board[0] = { 'O', 'X', 'O', 'X' };
board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const Move<char>& move) {
if (!move.has_origin()) return false;

int fx = move.get_from_x().value();
int fy = move.get_from_y().value();
int tx = move.get_x();
int ty = move.get_y();
char sym = move.get_symbol();

if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
if (board[fx][fy] != sym || board[tx][ty] != EMPTY) return false;
if (abs(fx - tx) + abs(fy - ty) != 1) return false;

board[fx][fy] = EMPTY;
board[tx][ty] = sym;
n_moves++;
return true;
}

bool FourByFourBoard::undo_move(const Move<char>& move) {
if (!move.has_origin()) return false;

int fx = move.get_from_x().value();
int fy = move.get_from_y().value();
int tx = move.get_x();
int ty = move.get_y();

if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;

board[tx][ty] = EMPTY;
board[fx][fy] = move.get_symbol();
n_moves--;
return true;
}

bool FourByFourBoard::has_three_in_a_row(char sym) const {
for (int i = 0; i < 4; i++) {
for (int j = 0; j < 2; j++) {
if (board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym) return true;
if (board[j][i] == sym && board[j + 1][i] == sym && board[j + 2][i] == sym) return true;
}
}

for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 2; j++) {
        if (board[i][j] == sym && board[i + 1][j + 1] == sym && board[i + 2][j + 2] == sym) return true;
        if (board[i][j + 2] == sym && board[i + 1][j + 1] == sym && board[i + 2][j] == sym) return true;
    }
}

return false;
}

int FourByFourBoard::count_two_in_a_row(char sym) const {
int count = 0;
auto check_line = [&](char a, char b, char c) {
int s = (a == sym) + (b == sym) + (c == sym);
int e = (a == EMPTY) + (b == EMPTY) + (c == EMPTY);
if (s == 2 && e == 1) count++;
};

for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 2; j++) {
        check_line(board[i][j], board[i][j + 1], board[i][j + 2]);
        check_line(board[j][i], board[j + 1][i], board[j + 2][i]);
    }
}

for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 2; j++) {
        check_line(board[i][j], board[i + 1][j + 1], board[i + 2][j + 2]);
        check_line(board[i][j + 2], board[i + 1][j + 1], board[i + 2][j]);
    }
}

return count;
}

bool FourByFourBoard::is_win(const Player<char>& player) const {
return has_three_in_a_row(player.get_symbol());
}

bool FourByFourBoard::is_draw(const Player<char>& player) const {
char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
return n_moves >= MAX_MOVES || get_valid_moves(opp).empty();
}

vector<Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
vector<Move<char>> moves;
int dx[4] = { -1, 1, 0, 0 };
int dy[4] = { 0, 0, -1, 1 };

for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
        if (board[r][c] == symbol) {
            for (int d = 0; d < 4; d++) {
                int nr = r + dx[d];
                int nc = c + dy[d];
                if (in_bounds(nr, nc) && board[nr][nc] == EMPTY) {
                    moves.push_back(Move<char>(nr, nc, symbol, r, c));
                }
            }
        }
    }
}
return moves;
}

unique_ptr<Board<char>> FourByFourBoard::clone() const {
return make_unique<FourByFourBoard>(*this);
}



FourByFourAIPlayer::FourByFourAIPlayer(string name, char symbol, int depth)
: Player<char>(name, symbol, PlayerType::AI), max_depth(depth) {}

int FourByFourAIPlayer::minimax(FourByFourBoard& board, int depth, int alpha, int beta,
bool is_maximizing, char ai_sym, char opp_sym) {
if (board.has_three_in_a_row(ai_sym)) return 100 + depth;
if (board.has_three_in_a_row(opp_sym)) return -100 - depth;
if (depth == 0 || board.get_n_moves() >= MAX_MOVES) {
return (board.count_two_in_a_row(ai_sym) - board.count_two_in_a_row(opp_sym)) * 10;
}

if (is_maximizing) {
    int max_eval = numeric_limits<int>::min();
    vector<Move<char>> moves = board.get_valid_moves(ai_sym);
    if (moves.empty()) return 0;

    for (const auto& move : moves) {
        board.update_board(move);
        int eval = minimax(board, depth - 1, alpha, beta, false, ai_sym, opp_sym);
        board.undo_move(move);
        max_eval = max(max_eval, eval);
        alpha = max(alpha, eval);
        if (beta <= alpha) break;
    }
    return max_eval;
}
else {
    int min_eval = numeric_limits<int>::max();
    vector<Move<char>> moves = board.get_valid_moves(opp_sym);
    if (moves.empty()) return 0;

    for (const auto& move : moves) {
        board.update_board(move);
        int eval = minimax(board, depth - 1, alpha, beta, true, ai_sym, opp_sym);
        board.undo_move(move);
        min_eval = min(min_eval, eval);
        beta = min(beta, eval);
        if (beta <= alpha) break;
    }
    return min_eval;
}
}

optional<Move<char>> FourByFourAIPlayer::choose_move() {
const Board<char>* base_board = get_board_ptr();
if (!base_board) return nullopt;

auto cloned = base_board->clone();
auto* board = dynamic_cast<FourByFourBoard*>(cloned.get());
if (!board) return nullopt;

char ai_sym = get_symbol();
char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

vector<Move<char>> moves = board->get_valid_moves(ai_sym);
if (moves.empty()) return nullopt;

int best_score = numeric_limits<int>::min();
Move<char> best_move = moves[0];

for (const auto& move : moves) {
    board->update_board(move);
    int score = minimax(*board, max_depth - 1, numeric_limits<int>::min(),
                        numeric_limits<int>::max(), false, ai_sym, opp_sym);
    board->undo_move(move);

    if (score > best_score) {
        best_score = score;
        best_move = move;
    }
}

return best_move;
}



FourByFourConsoleUI::FourByFourConsoleUI() : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> FourByFourConsoleUI::setup_players() {
array<shared_ptr<Player<char>>, 2> players;
char symbols[2] = { 'X', 'O' };

for (int i = 0; i < 2; ++i) {
    string label = "Player " + to_string(i + 1) + " (" + string(1, symbols[i]) + ")";
    string name = prompt_player_name(label);
    PlayerType type = prompt_player_type(label);

    if (type == PlayerType::HUMAN) {
        players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
    }
    else if (type == PlayerType::RANDOM) {
        players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
    }
    else {
        players[i] = make_shared<FourByFourAIPlayer>(name, symbols[i]);
    }
}

return players;
}

optional<Move<char>> FourByFourConsoleUI::get_human_move(const Player<char>& player) {
int fx, fy, tx, ty;
cout << player.get_name() << " (" << player.get_symbol()
<< "), enter source (row col) and destination (row col): ";

if (!(cin >> fx >> fy >> tx >> ty)) {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return nullopt;
}

return Move<char>(tx, ty, player.get_symbol(), fx, fy);
}