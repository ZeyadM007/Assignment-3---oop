#include "FourInRow.h"
#include <algorithm>

FourInRowBoard::FourInRowBoard() 
    : bgf::Board<char>(6, 7, ' ') {
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (!(col >= 0 && col < columns)) {
        return false;
    }
    
    int lowest_row = -1;
    for (int row = 5; row >= 0; --row) {
        if (board [row][col] == ' ') {
            lowest_row = row;
            break;
        }
    }
    if (lowest_row == -1) {
        return false;
    }

    board[lowest_row][col] = symbol;
    ++n_moves;
    return true;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRowBoard::has_four(char symbol) const {
    int directions[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] != symbol) {
                continue;
            }

            for (int d = 0; d < 4; ++d) {
                int row_dir = directions[d][0];
                int col_dir = directions[d][1];
                int count = 1;

                for (int i = 1; i < 4; ++i) {
                    int new_row = row + i * row_dir;
                    int new_col = col + i * col_dir;
                    if (in_bounds(new_row, new_col)) {
                        if (board[new_row][new_col] == symbol) {
                            count++;
                        } else {
                            break;
                        }
                    } else {
                        break;
                    }
                }

                if (count >= 4) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    if (n_moves >= rows * columns) {
        return true;
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid_moves;
    for (int col = 0; col < columns; ++col) {
        if (board[0][col] == ' ') {
            valid_moves.emplace_back(0, col, symbol);
        }
    }
    return valid_moves;
}

FourInRowAIPlayer::FourInRowAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FourInRowAIPlayer::opponent_symbol() const {
    return (get_symbol() == 'X') ? 'O' : 'X';
}

int FourInRowAIPlayer::minimax(const FourInRowBoard& sim_board, char current_symbol, int depth) const {
    char ai_symbol = get_symbol();
    char opponent = opponent_symbol();

    if (sim_board.has_four(ai_symbol)) return 1000000 + depth;
    if (sim_board.has_four(opponent)) return -1000000 - depth;
    if (sim_board.get_n_moves() == 42) return 0;
    if (depth == 0) return evaluate_board(sim_board);
    
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);
    if (moves.empty()) {
        return 0;
    }

    bool maximizing = (current_symbol == ai_symbol);
    int best_score = maximizing ? -2000000 : 2000000;

    for (const auto& move : moves) {
        auto next_board_base = sim_board.clone();
        auto* next_board = dynamic_cast<FourInRowBoard*>(next_board_base.get());
        if (!next_board) {
            continue;
        }
        next_board->update_board(move);
        int score = minimax(*next_board, current_symbol == ai_symbol ? opponent : ai_symbol, depth - 1);

        if (maximizing) {
            best_score = std::max(best_score, score);
        }
        else {
            best_score = std::min(best_score, score);
        }
    }
    return best_score;
}

int FourInRowAIPlayer::evaluate_window(const std::vector<char>& window) const {
    char ai = get_symbol();
    char opponent = opponent_symbol();

    int ai_count = 0;
    int opponent_count = 0;
    int empty_count = 0;

    for (char cell : window) {
        if (cell == ai) {
            ai_count++;
        }
        else if (cell == opponent) {
            opponent_count++;
        }
        else {
            empty_count++;
        }
    }

    if (ai_count == 3 && empty_count == 1) return 50;
    if (ai_count == 2 && empty_count == 2) return 10;

    if (opponent_count == 3 && empty_count == 1) return -60;
    if (opponent_count == 2 && empty_count == 2) return -10;

    return 0;
}

int FourInRowAIPlayer::evaluate_board(const FourInRowBoard& sim_board) const {
    int score = 0;
    const auto& board = sim_board.get_board_matrix();

    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 4; col++) {
            std::vector<char> window;
            for (int i = 0; i < 4; i++) {
                window.push_back(board[row][col + i]);
            }
            score += evaluate_window(window);
        }
    }

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 7; col++) {
            std::vector<char> window;
            for (int i = 0; i < 4; i++) {
                window.push_back(board[row + i][col]);
            }
            score += evaluate_window(window);
        }
    }

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 4; col++) {
            std::vector<char> window;
            for (int i = 0; i < 4; i++) {
                window.push_back(board[row + i][col + i]);
            }
            score += evaluate_window(window);
        }
    }

    for (int row = 0; row < 3; row++) {
        for (int col = 3; col < 7; col++) {
            std::vector<char> window;
            for (int i = 0; i < 4; i++) {
                window.push_back(board[row + i][col - i]);
            }
            score += evaluate_window(window);
        }
    }

    for (int row = 0; row < 6; row++) {
        if (board[row][3] == get_symbol()) {
            score += 3;
        }
    }

    return score;
}

std::optional<bgf::Move<char>> FourInRowAIPlayer::choose_move() {
    auto* board = dynamic_cast<const FourInRowBoard*>(get_board_ptr());

    if (!board) {
        return std::nullopt;
    }

    auto moves = board->get_valid_moves(get_symbol());

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -2000000;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        auto next_board_base = board->clone();
        auto* next_board = dynamic_cast<FourInRowBoard*>(next_board_base.get());

        if (!next_board) {
            continue;
        }

        next_board->update_board(move);

        int score = minimax(
            *next_board,
            opponent_symbol(),
            4
        );

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourInRowConsoleUI::FourInRowConsoleUI()
    : bgf::ConsoleUI<char>(7) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInRowAIPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 -> 6 only): ";

    while (!(std::cin >> y) || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a numbers between 0 and 6 only: ";
    }

    return bgf::Move<char>(0, y, player.get_symbol());
}

void play_four_in_row() {
    auto ui = std::make_shared<FourInRowConsoleUI>();
    auto board = std::make_shared<FourInRowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}