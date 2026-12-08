#include "Numerical.h"
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (num < 1 || num > 9 || used_numbers[num]) {
        return false;
    }

    // اللاعب الأول (أدوار زوجية: 0,2,4,6,8) يلعب فردي، والثاني يلعب زوجي
    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && (num % 2 == 0)) return false;
    if (!is_odd_turn && (num % 2 != 0)) return false;

    board[x][y] = num;
    used_numbers[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    int num = board[x][y];
    used_numbers[num] = false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& /*player*/) const {
    auto check_line = [](int a, int b, int c) {
        return a != BLANK && b != BLANK && c != BLANK && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2]) ||
            check_line(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    return check_line(board[0][0], board[1][1], board[2][2]) ||
           check_line(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    int start = (symbol == 1) ? 1 : 2; // 1 للفردي، 2 للزوجي

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num = start; num <= 9; num += 2) {
                    if (!used_numbers[num]) {
                        moves.emplace_back(i, j, num);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
        case bgf::PlayerType::AI: // مؤقتاً لحد ما تضيف Smart AI لو هتعمل البونص
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    std::string range = (player.get_symbol() == 1) ? "odd: 1,3,5,7,9" : "even: 2,4,6,8";

    std::cout << "\n" << player.get_name() << " (" << range
              << "), enter x, y (0 to 2) and number: ";

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x y (0-2) and a valid number (1-9): ";
    }

    return bgf::Move<int>(x, y, num);
}