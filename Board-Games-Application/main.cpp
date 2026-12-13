#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInARow.h"
#include "FiveByFiveXO.h"
#include "WordXO.h"
#include "MisereBoard.h"
#include "DiamondBoard.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "MemoryXO.h"
#include "NumericalXO.h"
#include "InfinityTicTacToe.h"
#include "XO_Game.h"

#include <iostream>
#include <memory>

int main() {
    while (true) {
        std::cout << "\n========================================\n"
            << "          BOARD GAMES MENU\n"
            << "========================================\n"
            << "  1. SUS\n"
            << "  2. Four-in-a-row\n"
            << "  3. 5x5 Tic-Tac-Toe\n"
            << "  4. Word Tic-Tac-Toe\n"
            << "  5. Misere Tic-Tac-Toe\n"
            << "  6. Diamond Tic-Tac-Toe\n"
            << "  7. 4x4 Tic-Tac-Toe\n"
            << "  8. Pyramid Tic-Tac-Toe\n"
            << "  9. Memory Tic-Tac-Toe\n"
            << " 10. Numerical Tic-Tac-Toe\n"
            << " 11. Infinity Tic-Tac-Toe\n"
            << " 12. Classic Tic-Tac-Toe (X-O)\n"
            << "  0. Exit\n"
            << "========================================\n"
            << "Choose an option: ";

        int choice;

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            std::cout << "Invalid input. Try again.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "\nGoodbye!\n";
            break;
        }

        if (choice == 1) {
            auto board = std::make_shared<SUS_Board>();
            auto ui = std::make_shared<SUS_UI>(board);
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();

            board->display_scores();

            std::cout << "\n========== GAME OVER ==========\n";

            if (board->is_win(*players[0])) {
                std::cout << players[0]->get_name() << " is the winner!\n";
            }
            else if (board->is_win(*players[1])) {
                std::cout << players[1]->get_name() << " is the winner!\n";
            }
            else {
                std::cout << "It's a draw!\n";
            }
        }
        else if (choice == 2) {
            auto board = std::make_shared<FourInARowBoard>();
            auto ui = std::make_shared<FourInARowUI>(board);
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 3) {
            auto board = std::make_shared<FiveByFiveBoard>();
            auto ui = std::make_shared<FiveByFiveConsoleUI>(board);
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 4) {
            auto board = std::make_shared<WordBoard>();
            auto ui = std::make_shared<WordConsoleUI>(board);
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 5) {
            auto board = std::make_shared<MisereBoard>();
            auto ui = std::make_shared<MisereConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 6) {
            auto board = std::make_shared<DiamondBoard>();
            auto ui = std::make_shared<DiamondUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 7) {
            auto board = std::make_shared<FourByFourBoard>();
            auto ui = std::make_shared<FourByFourConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 8) {
            auto board = std::make_shared<PyramidBoard>();
            auto ui = std::make_shared<PyramidConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 9) {
            auto board = std::make_shared<MemoryXOBoard>();
            auto ui = std::make_shared<MemoryXOConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 10) {
            auto board = std::make_shared<NumericalBoard>();
            auto ui = std::make_shared<NumericalConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<int> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 11) {
            auto board = std::make_shared<InfinityBoard>();
            auto ui = std::make_shared<InfinityConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else if (choice == 12) {
            auto board = std::make_shared<XOBoard>();
            auto ui = std::make_shared<XOConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }
        else {
            std::cout << "Invalid choice. Try again.\n";
        }
    }

    return 0;
}