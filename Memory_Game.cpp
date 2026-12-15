#include "Memory_Game.h"
#include <iostream>
#include <limits>



// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {

        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }


    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    std::vector<std::vector<char>> shown = board;

    for (auto& row : shown) {
        for (char& cell : row) {
            if (cell != BLANK) {
                cell = HIDDEN;
            }
        }
    }
    return shown;
}

// ==================== MemoryPlayer ====================

MemoryPlayer::MemoryPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM) {
}

std::optional<bgf::Move<char>> MemoryPlayer::choose_move() {
    const bgf::Board<char>* b = this->get_board_ptr();
    if (!b) return std::nullopt;


    std::vector<std::vector<char>> shown = b->get_display_matrix();

    std::vector<bgf::Move<char>> options;
    for (int i = 0; i < b->get_rows(); ++i) {
        for (int j = 0; j < b->get_columns(); ++j) {
            if (shown[i][j] == MemoryBoard::BLANK) {
                options.emplace_back(i, j, this->symbol);
            }
        }
    }

    if (options.empty()) return std::nullopt;

    std::uniform_int_distribution<int> dist(0, static_cast<int>(options.size()) - 1);
    return options[dist(rng)];
}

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
        // case bgf::PlayerType::AI:
        //    return std::make_shared<bgf::MemoryMinmaxPlayer<char>>(name, symbol); //check if there is MemoryMinmaxPlayer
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