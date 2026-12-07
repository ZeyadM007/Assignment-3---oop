// MemoryConsoleUI
#include "MemoryConsoleUI.h"
#include <memory>
#include <iostream>
#include <string>
#include <array>

MemoryConsoleUI::MemoryConsoleUI() 
    : bgf::ConsoleUI<char>(3) {
    }

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<bgf::MemoryMinmaxPlayer<char>>(name, symbol); //check if there is MemoryMinmaxPlayer
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { //check symbols A and B or X and O
        create_player("Player 1", 'A'),
        create_player("Player 2", 'B')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter your move (row and column): ";
    
     while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers for row and column: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}