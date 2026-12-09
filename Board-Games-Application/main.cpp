
#include "BoardGame_Framework.h"
#include "MemoryXO.h"
#include "NumericalXO.h"
#include "SUS_Game.h"

#include <iostream>
#include <memory>

// ============================================================
// Main Menu & Program Entry Point
// ============================================================

int main() {
    while (true) {
        std::cout << "\n========================================\n"
            << "          BOARD GAMES MENU\n"
            << "========================================\n"
            << "  1. Memory Tic-Tac-Toe\n"
            << "  2. Numerical Tic-Tac-Toe\n"
            << "  3. SUS\n"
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
            auto board = std::make_shared<MemoryXOBoard>();
            auto ui = std::make_shared<MemoryXOConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
        }

        else if (choice == 2) {
            auto board = std::make_shared<NumericalBoard>();
            auto ui = std::make_shared<NumericalConsoleUI>();
            auto players = ui->setup_players();

            bgf::GameEngine<int> engine(board, players, ui);
            engine.run();
        }

        else if (choice == 3) {
            auto board = std::make_shared<SUS_Board>();
            auto ui = std::make_shared<SUS_UI>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();

            board->display_scores();

            std::cout << "\n========== GAME OVER ==========\n";

            if (board->is_win(*players[0])) {
                std::cout << players[0]->get_name()
                          << " is the winner!\n";
            }
            else if (board->is_win(*players[1])) {
                std::cout << players[1]->get_name()
                          << " is the winner!\n";
            }
            else {
                std::cout << "It's a draw!\n";
            }
        }

        else {
            std::cout << "Invalid choice. Try again.\n";
        }
    }

    return 0;
}
