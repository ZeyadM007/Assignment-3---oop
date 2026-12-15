#include "BoardGame_Framework.h"
#include "Memory_Game.h"
#include "Numerical_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "SUS.h"
#include "FourInRow.h"
#include "FourByFourBoard.h"
#include "Misere_Game.h"
#include "Pyramid_Game.h"
#include "Diamond_Game.h"
//#include "Infinity_Game.h"

#include <iostream>
#include <limits>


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

void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

/*void ininity_play() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}*/

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "      FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Memory Game (3x3)\n"
            << "2. Numerical Game (3x3)\n"
            << "3. Five By Five Game (5x5)\n"
            << "4. Word Tic-Tac-Toe (3x3)\n"
            << "5. SUS Game (3x3)\n"
            << "6. Four In A Row (6x7)\n"
            << "7. Four By Four (4x4)\n"
            << "8. Misere Tic-Tac-Toe (3x3)\n"
            << "9. Pyramid Game\n"
            << "10. Diamond Game (7x7 diamond)\n"
            //<< "11. Infinity Game (3x3)"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting FCAI Board Games. Goodbye!\n";
            break;
        }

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

        case 6:
            play_four_in_row();
            break;

        case 7:
            play_four_by_four();
            break;

        case 8:
            play_misere();
            break;

        case 9:
            play_pyramid();
            break;

        case 10:
            play_diamond();
            break;
        /*case 11:
            play_infinity();*/
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
