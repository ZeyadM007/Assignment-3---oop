#include "SUS.h"
#include <limits>
#include <iostream>

// ==================== XOBoard ====================

void SUSBoard::update_score(const bgf::Move<char>& move) {
    char s = move.get_symbol();
    int x = move.get_x();
    int y = move.get_y();
    for (int i = -2; i <= 0; ++i) {
        if (in_bounds(x + i, y) && in_bounds(x + i + 1, y) && in_bounds(x + i + 2, y)) {
            if (board[x + i][y] == 'S' && board[x + i + 1][y] == 'U' && board[x + i + 2][y] == 'S') {
                if (s == 'S') {
                    ++s_score;
                } else if (s == 'U') {
                    ++u_score;
                }
            }
        }

        if (in_bounds(x, y + i) && in_bounds(x, y + i + 1) && in_bounds(x, y + i + 2)) {
            if (board[x][y + i] == 'S' && board[x][y + i + 1] == 'U' && board[x][y + i + 2] == 'S') {
                if (s == 'S') {
                    ++s_score;
                } else if (s == 'U') {
                    ++u_score;
                }
            }
        }

        if (in_bounds(x + i, y + i) && in_bounds(x + i + 1, y + i + 1) && in_bounds(x + i + 2, y + i + 2)) {
            if (board[x + i][y + i] == 'S' && board[x + i + 1][y + i + 1] == 'U' && board[x + i + 2][y + i + 2] == 'S') {
                if (s == 'S') {
                    ++s_score;
                } else if (s == 'U') {
                    ++u_score;
                }
            }
        }

        if (in_bounds(x + i, y - i) && in_bounds(x + i + 1, y - i - 1) && in_bounds(x + i + 2, y - i - 2)) {
            if (board[x + i][y - i] == 'S' && board[x + i + 1][y - i - 1] == 'U' && board[x + i + 2][y - i - 2] == 'S') {
                if (s == 'S') {
                    ++s_score;
                } else if (s == 'U') {
                    ++u_score;
                }
            }
        }
    }
}

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, ' ') {
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

int SUSBoard::get_s_score() const {
    return s_score;
}

int SUSBoard::get_u_score() const {
    return u_score;
}

SmartAIPlayer::SmartAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char SmartAIPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SmartAIPlayer::minimax(const SUSBoard& sim_board, char current_symbol) const {
    if (sim_board.get_n_moves() == 9) {
        int my_score = (this->symbol == 'S')
            ? sim_board.get_s_score()
            : sim_board.get_u_score();

        int opponent_score = (this->symbol == 'S')
            ? sim_board.get_u_score()
            : sim_board.get_s_score();

        return my_score - opponent_score;
    }

    bool maximizing = (current_symbol == this->symbol);

    int best_score = maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();
    
    for (const auto& move : sim_board.get_valid_moves(current_symbol)) {
        auto child_base = sim_board.clone();
        auto* child = dynamic_cast<SUSBoard*>(child_base.get());

        if (!child) {
            continue;
        }

        if (!child->update_board(move)) {
            continue;
        }

        char next_symbol = (current_symbol == 'S') ? 'U' : 'S';
        int score = minimax(*child, next_symbol);

        if (maximizing && score > best_score) {
            best_score = score;
        }
        else if (!maximizing && score < best_score) {
            best_score = score;
        }
    }

    return best_score;
}

    
std::optional<bgf::Move<char>> SmartAIPlayer::choose_move() {   
    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board) {
        return std::nullopt;
    }

    const SUSBoard* sus_board = dynamic_cast<const SUSBoard*>(board);

    if (!sus_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates =
        sus_board->get_valid_moves(this->symbol);

    if (candidates.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        auto child_base = sus_board->clone();
        auto* child = dynamic_cast<SUSBoard*>(child_base.get());

        if (!child || !child->update_board(move)) {
            continue;
        }

        int score = minimax(*child, opponent_symbol());

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    
    return best_move;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int X = move.get_x();
    int Y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(X, Y) || board[X][Y] != ' ') {
        return false; // Invalid move
    }

    board[X][Y] = symbol;
    ++n_moves;
    update_score(move);
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    if (n_moves < 9) {
        return false;
    }

    if (s_score > u_score && symbol == 'S') {
        return true;
    } else if (u_score > s_score && symbol == 'U') {
        return true;
    }
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && s_score == u_score;
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == ' ') {
                valid_moves.emplace_back(i, j, symbol);
            }
        }
    }
    return valid_moves;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<SmartAIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    char first_symbol;
    char second_symbol;
    do {
        std::cout << "Player one choose S or U, player 2 will receive other letter automatically." << std::endl;
        std::cin >> first_symbol;
        if (first_symbol != 'S' && first_symbol != 'U') {
            std::cout << "Invalid symbol. Type S or U for Player 1." << std::endl;
        }
        second_symbol = (first_symbol == 'S') ? 'U' : 'S';
    } while (first_symbol != 'S' && first_symbol != 'U');

    return {
        create_player("Player 1", first_symbol),
        create_player("Player 2", second_symbol)
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}