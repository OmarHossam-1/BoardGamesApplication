#include "NumericalBoard.h"

NumericalBoard::NumericalBoard():bgf::Board<int>(3,3,0){
    for(int i=0;i<10;i++){
    used_numbers[i]=false;
    }
}
bool NumericalBoard::update_board(const bgf::Move<int> &move){
    int x=move.get_x();
    int y=move.get_y();
    int num=move.get_symbol();

    if(!in_bounds(x,y)||board[x][y]!=0){ // 1. هل الرقم جوه البورد؟ وهل هو المكان بتاعه فاضي؟
        return false;
    }
    if(num<1||num>9||used_numbers[num]){ // 2. نشوف هل الرقم بين 1,9 وهل اتلعب قبل كده
        return false;
    }
    bool is_odd_turn=(n_moves % 2 == 0); // 3. التأكد إن الرقم فردي في الدور الفردي، وزوجي في الدور الزوجي
    if(is_odd_turn && (num%2==0)){ // دوره فردي ولعب زوجي -> مرفوض
        return false;
    }
    if(!is_odd_turn && (num%2!=0)){ // دوره زوجي ولعب فردي -> مرفوض
        return false;
    }

   // 4. لو عدّى من كل اللي فات يبقى النقلة صح -> نفّذها
    board[x][y]=num;
    used_numbers[num]=true;
    n_moves++;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int> &player) const {
    (void) player; // عشان نتفادى تحذير Unused parameter
    // 1. نختبر الـ 3 صفوف والـ 3 أعمدة
    for(int i=0;i<3;i++) {
        if (board[i][0] !=0 && board[i][1] !=0 && board[i][2] !=0 ) {
            if (board[i][0] + board[i][1] + board[i][2] ==15) {
                return true;
            }
        }
        if (board[0][i] !=0 && board[1][i] !=0 && board[2][i]!=0 ) {
            if (board[0][i] + board[1][i] + board[2][i] == 15) {
                return true;
            }
        }
    }
    // 2. نختبر القطر الرئيسي
    if (board[0][0] !=0 && board[1][1] !=0 && board[2][2] !=0) {
        if (board[0][0]+board[1][1]+board[2][2] == 15 ) {
            return true;
        }
    }
    // 2. نختبر القطر العكسي
    if (board[2][0] !=0 && board[1][1] !=0 && board[0][2] !=0) {
        if (board[2][0] + board[1][1] + board[0][2] == 15 ) {
            return true;
        }
    }
    // 4. لو مفيش أي خط كسب بعد ما شيكنا على الكل
    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player)const {
    (void) player; // عشان نتفادى تحذير Unused parameter
    return( n_moves == 9 && !is_win(player));
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    (void) symbol; // عشان نتفادى تحذير Unused parameter
    std::vector<bgf::Move<int>> moves;
    bool is_odd_turn=(n_moves % 2 == 0);
    for (int x=0;x<3;x++) {
        for (int y=0;y<3;y++) {
            if (board[x][y]==0) {
                for (int num=1; num<=9; num++ ) {
                    if (!used_numbers[num]) {
                        if ((is_odd_turn && (num % 2 !=0)) ||(!is_odd_turn && (num % 2 ==0))) {
                            moves.push_back(bgf::Move<int>(x,y,num));
                        }
                    }
                }
            }
        }
    }
    return moves;
}