#include "NumericalConsoleUI.h"
#include <iostream>
#include <limits>
#include <string>

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto createPlayer = [this](const std::string& label, int tag) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        while (type == bgf::PlayerType::AI) {
            display_message("AI isn't available right now.");
            type = prompt_player_type(label);
        }

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<int>>(name, tag, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<int>>(name, tag);
    };

    return {
        createPlayer("Player 1 (odd)", 1),
        createPlayer("Player 2 (even)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    std::cout << "It's " << player.get_name() << "'s turn!\n";
    const bool parity = (player.get_symbol() % 2 != 0);
    const auto* board = player.get_board_ptr();
    bool used[10]{false};

    if (board != nullptr) {
        const auto& matrix = board->get_board_matrix();
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (matrix[i][j] >= 1 && matrix[i][j] <= 9) {
                    used[matrix[i][j]] = true;
                }
            }
        }
        std::cout << "Available numbers: ";
        for (int i = (parity ? 1 : 2); i < 10; i += 2) {
            if (!used[i]) {
                std::cout << i << ' ';
            }
        }
        std::cout << '\n';
    }

    display_message("Enter row (0 - 2), column (0 - 2) and number.");
    int x, y, n;
    while (!(std::cin >> x >> y >> n) || x < 0 || x > 2 || y < 0 || y > 2 ||
           n < 1 || n > 9 || (n % 2 != 0) != parity || used[n]) {
        display_message("Invalid input, try again.");
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    return bgf::Move<int>(x, y, n);
}
