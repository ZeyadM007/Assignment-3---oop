#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

// ==================== FiveByFiveBoard ====================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

char FiveByFiveBoard::other_symbol(char symbol) {
    return (symbol == 'X') ? 'O' : 'X';
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

  
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

  
    if (n_moves >= TOTAL_MOVES) {
        return false;
    }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


int FiveByFiveBoard::count_sequences(char symbol) const {
    
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    int count = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                int r2 = r + 2 * dr[d];
                int c2 = c + 2 * dc[d];
                if (!in_bounds(r2, c2)) continue;

                if (board[r][c] == symbol &&
                    board[r + dr[d]][c + dc[d]] == symbol &&
                    board[r2][c2] == symbol) {
                    ++count;
                }
            }
        }
    }
    return count;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < TOTAL_MOVES) return false;
    char s = player.get_symbol();
    return count_sequences(s) > count_sequences(other_symbol(s));
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < TOTAL_MOVES) return false;
    char s = player.get_symbol();
    return count_sequences(s) < count_sequences(other_symbol(s));
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < TOTAL_MOVES) return false;
    char s = player.get_symbol();
    return count_sequences(s) == count_sequences(other_symbol(s));
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= TOTAL_MOVES) return moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        while (type == bgf::PlayerType::AI) {
            display_message("Smart AI isn't available for this game.");
            type = prompt_player_type(label);
        }

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

// ==================== play_five_by_five ====================

void play_five_by_five() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    ui->display_message("\n5x5 Tic-Tac-Toe: 24 moves, the most three-in-a-row sequences wins.");

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    ui->display_message("Final score - X: " + std::to_string(board->count_sequences('X'))
        + "  O: " + std::to_string(board->count_sequences('O')));
}
