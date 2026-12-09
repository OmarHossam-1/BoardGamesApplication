#include "SUS_Game.h"

int main() {

    auto board = std::make_shared<SUS_Board>();
    auto ui = std::make_shared<SUS_UI>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();

    board->display_scores();

    std::cout << "\n========== GAME OVER ==========\n";

    if (board->is_win(*players[0]))
        std::cout << players[0]->get_name() << " is the winner!\n";

    else if (board->is_win(*players[1]))
        std::cout << players[1]->get_name() << " is the winner!\n";

    else
        std::cout << "It's a draw!\n";

    return 0;
}
