#include "Numerical_Game.h"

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
    int start = (symbol % 2 != 0) ? 1 : 2;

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
    bool used[10]{ false };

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