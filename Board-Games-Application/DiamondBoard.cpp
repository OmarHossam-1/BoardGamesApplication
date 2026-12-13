#include "DiamondBoard.h"
#include <limits>
#include <iostream>
#include <algorithm>
#include <cmath>
using namespace std;
using namespace bgf;
DiamondBoard::DiamondBoard():Board<char>(5,5,' ') {
    for (int r=0;r<5; r++) {
        for (int c=0;c<5; c++) {
            if (is_inside_diamond(r,c)){board[r][c]=' ';}
            else {
                board[r][c]='#';
            }
        }
    }
}

bool DiamondBoard::is_inside_diamond(int r, int c) const {
    if (r < 0 || r >= 5 || c < 0 || c >= 5)return false;
       return abs(r-2)+abs(c-2)<=2;
}

bool DiamondBoard::update_board(const Move<char> &move) {
    int r=move.get_x();
    int c=move.get_y();
    char sym=move.get_symbol();

    if (!is_inside_diamond(r,c) || board[r][c] != ' ') {
        return false;
    }
    board[r][c]=sym;
    n_moves++;
    return true;
}

bool DiamondBoard::undo_move(const Move<char> &move) {
    int r = move.get_x();
    int c = move.get_y();
    if (!is_inside_diamond(r, c) || board[r][c] == ' ') {
        return false;
    }
    board[r][c] = ' ';
    n_moves--;
    return true;
}

unique_ptr<Board<char>> DiamondBoard::clone() const {
    return make_unique<DiamondBoard>(*this);
}
bool DiamondBoard::is_draw(const Player<char> &player)const {
    return (n_moves == 13 && !is_win(player));
}

vector<Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;

    for (int r=0;r<5; r++) {
        for (int c=0; c<5; c++) {
            if (is_inside_diamond(r,c)) {
                if (board[r][c] == ' ')
                    moves.push_back(Move<char>(r,c,symbol));

            }

        }
    }
    return moves;
}

bool DiamondBoard::is_win(const Player<char> &player) const {
    char sym=player.get_symbol();
    int dr[4]={0,1,1,1};
    int dc[4]={1,0,1,-1};
    int max_len[4]={0,0,0,0};

    for  (int r=0; r<5; r++) {
        for (int c=0; c<5; c++) {
            if (is_inside_diamond(r,c)) {
                if (board[r][c] == sym) {
                    for (int d=0;d<4;d++) {
                        int nr=r;
                        int nc=c;
                        int len=0;
                        while (is_inside_diamond(nr,nc) && board[nr][nc]==sym) {
                            len++;
                            nr+=dr[d];
                            nc+=dc[d];

                        }
                        if (len>max_len[d]) {
                            max_len[d]=len;
                        }

                    }
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (i != j && max_len[i] >= 4 && max_len[j] >= 3) {
                return true;
            }
        }
    }
    return false;
}

DiamondUI::DiamondUI():ConsoleUI<char>(3) { }

array<shared_ptr<Player<char>>, 2> DiamondUI::setup_players() {
    array<shared_ptr<Player<char>>, 2> players;
    string Labels[2] = {"Player X", "Player O"};
    char Symbols[2] = {'X', 'O'};

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(Labels[i]); // <--- السطر ده اللي هيسألك عن الاسم
        PlayerType type = prompt_player_type(Labels[i]);

        if (type == PlayerType::HUMAN) {
            players[i] = make_shared<Player<char>>(name, Symbols[i], PlayerType::HUMAN);
        } else if (type == PlayerType::AI) {
            players[i] = make_shared<DiamondMinimaxPlayer>(name, Symbols[i]);
        } else {
            players[i] = make_shared<RandomPlayer<char>>(name, Symbols[i]);
        }
    }
    return players;
}


optional<Move<char>> DiamondUI::get_human_move(const Player<char>& player) {
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-4): ";
    int x, y;
    while (!(cin>>x>>y)||x<0||x>4||y<0||y>4) {
       cin.clear();
       cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout<<"Invalid input, Please enter two numbers between 0 and 4: ";

    }
    return Move<char>(x,y,player.get_symbol());
}

// ==================== Smart AI (Simple Minimax) ====================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(string name, char symbol): Player<char>(name, symbol, PlayerType::AI) {}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::minimax(Board<char>& b, int depth, bool is_ai_turn) const {
    Player<char> ai(name, symbol, PlayerType::AI);
    Player<char> opp("Opp", opponent_symbol(), PlayerType::HUMAN);

    if (b.is_win(ai))  return 10 - depth;
    if (b.is_win(opp)) return depth - 10;
    if (b.is_draw(ai) || depth == 3) return 0;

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

optional<Move<char>> DiamondMinimaxPlayer::choose_move() {
    auto b = get_board_ptr()->clone();
    auto moves = b->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;

    for (auto m : moves) {
        if (m.get_x() == 2 && m.get_y() == 2) return m;
    }

    int best_score = -1000;
    Move<char> best_move = moves[0];

    for (auto m : moves) {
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