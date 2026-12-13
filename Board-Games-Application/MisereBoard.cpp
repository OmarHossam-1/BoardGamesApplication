#include "MisereBoard.h"
#include <iostream>
#include <limits>
MisereBoard::MisereBoard():bgf::Board<char>(3,3,' ') { }

bool MisereBoard::update_board(const bgf::Move<char> &move) {
    int x = move.get_x();
    int y = bmove.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x,y)||board[x][y]!=' ') {
        return false;
    }
    board[x][y]=sym;
    n_moves++;
    return true;
}

bool MisereBoard::is_lose(const bgf::Player<char> &player) const {

    char sym = player.get_symbol();

    for (int i=0 ;i<3;i++) {
        if (board[i][0]==sym && board[i][1] ==sym && board[i][2]==sym)return true;
        if (board[0][i]==sym && board[1][i] ==sym && board[2][i] ==sym)return true;

    }
    if (board[0][0]==sym && board[1][1]==sym && board[2][2]==sym)return true;

    if (board[0][2]==sym && board[1][1]==sym && board[2][0]==sym)return true;

    return false;
}

bool MisereBoard::is_draw(const bgf::Player<char> &player) const {
   return (n_moves==9 && !is_lose(player)) ;
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int x=0; x<3;x++) {
        for (int y=0; y<3;y++) {
            if (board[x][y]==' ') {
                moves.push_back(bgf::Move<char>(x,y,symbol));
            }
        }
    }
    return moves;
}

MisereConsoleUI::MisereConsoleUI():bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>,2> MisereConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>,2> players;
    std::string Labels[2] = {"Player X","Player O"};
    char Symbols[2]= {'X','O'};
    for (int i=0;i<2;i++) {
        std::string name = prompt_player_name(Labels[i]);
        bgf::PlayerType type = prompt_player_type(Labels[i]);

        if (type==bgf::PlayerType::HUMAN) {
            players[i]=std::make_shared<bgf::Player<char>>(name,Symbols[i],bgf::PlayerType::HUMAN);
        }
        else {
            players[i]=std::make_shared<bgf::RandomPlayer<char>>(name,Symbols[i]);
        }

    }
    return players;
}

std::optional<bgf::Move<char> > MisereConsoleUI::get_human_move(const bgf::Player<char> &player) {
    int x,y;
    std::cout<<"\n"<<player.get_name()<<" ("<<player.get_symbol()<<"), enter x and y (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout<<"Ivalid input. Please enter two numbers between 0 and 2: ";

    }
    return bgf::Move<char>(x,y,player.get_symbol());
}
