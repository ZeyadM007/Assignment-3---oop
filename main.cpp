#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "Numerical_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "SUS.h"
//#include "Infinity_Game.h"
#include <iostream>



void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_five_by_five() {}
void play_word_tictactoe() {}
void play_sus() {}

/*void play_infinity() {
    std::cout << "Infinity Game is not implemented yet.\n";
}*/

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory Game (3x3)\n"
            << "2. Numerical Game (3x3)\n"
            << "3. Five By Five Game (5x5)\n"
            << "4. Word Tic-Tac-Toe (5x5)\n"
            << "5. SUS Game (3x3)\n"
            //<< "6. Infinity Game (4x4)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1:
                play_memory();
                break;
            case 2:
                play_numerical();
                break;
            case 3:
                play_five_by_five();
                break;
            case 4:
                play_word_tictactoe();
                break;
            case 5:
                play_sus();
                break;
            /*case 6:
                play_infinity();
                break;*/
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}