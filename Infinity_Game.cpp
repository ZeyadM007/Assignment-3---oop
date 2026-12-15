#include "Infinity_Game.h"
#include <iostream>
#include <limits>

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    n_moves++;
    active_moves.push_back(move);

    if (active_moves.size() > MAX_ACTIVE_MOVES) {
        bgf::Move<char> oldest = active_moves.front();
        active_moves.pop_front();
        board[oldest.get_x()][oldest.get_y()] = BLANK;
        vanished_history.push_back(oldest);
    } else {
        vanished_history.push_back(std::nullopt);
    }

    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || active_moves.empty() || vanished_history.empty()) {
        return false;
    }

    const bgf::Move<char>& last = active_moves.back();
    if (last.get_x() != x || last.get_y() != y || last.get_symbol() != symbol) {
        return false;
    }

    active_moves.pop_back();
    board[x][y] = BLANK;
    n_moves--;

    std::optional<bgf::Move<char>> restored = vanished_history.back();
    vanished_history.pop_back();
    if (restored.has_value()) {
        board[restored->get_x()][restored->get_y()] = restored->get_symbol();
        active_moves.push_front(*restored);
    }

    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char c = player.get_symbol();

    for (int i = 0; i < SIZE; ++i) {
        if ((board[i][0] == c && board[i][1] == c && board[i][2] == c) ||
            (board[0][i] == c && board[1][i] == c && board[2][i] == c)) {
            return true;
        }
    }

    return (board[0][0] == c && board[1][1] == c && board[2][2] == c) ||
           (board[0][2] == c && board[1][1] == c && board[2][0] == c);
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

const std::deque<bgf::Move<char>>& InfinityBoard::get_active_moves() const {
    return active_moves;
}

std::optional<bgf::Move<char>> InfinityBoard::peek_next_vanish() const {
    if (active_moves.size() == MAX_ACTIVE_MOVES) {
        return active_moves.front();
    }
    return std::nullopt;
}

namespace {
    constexpr int SEARCH_DEPTH = 6;
    constexpr int WIN_SCORE = 10000;
    constexpr int INF = 1000000;
}

InfinityAIPlayer::InfinityAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char InfinityAIPlayer::opponent_symbol() const {
    return (get_symbol() == 'X') ? 'O' : 'X';
}

int InfinityAIPlayer::evaluate(const bgf::Board<char>& board) const {
    bgf::Player<char> me("AI", get_symbol(), bgf::PlayerType::HUMAN);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (board.is_win(me)) {
        return WIN_SCORE;
    }

    if (board.is_win(opponent)) {
        return -WIN_SCORE;
    }

    const auto& grid = board.get_board_matrix();

    const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},

        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},

        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    int score = 0;

    for (const auto& line : lines) {
        int my_count = 0;
        int opponent_count = 0;

        for (const auto& cell : line) {
            char value = grid[cell[0]][cell[1]];

            if (value == get_symbol()) {
                my_count++;
            }
            else if (value == opponent_symbol()) {
                opponent_count++;
            }
        }

        if (my_count > 0 && opponent_count == 0) {
            if (my_count == 1) score += 3;
            else if (my_count == 2) score += 15;
        }
        else if (opponent_count > 0 && my_count == 0) {
            if (opponent_count == 1) score -= 3;
            else if (opponent_count == 2) score -= 15;
        }
    }

    if (grid[1][1] == get_symbol()) {
        score += 2;
    }
    else if (grid[1][1] == opponent_symbol()) {
        score -= 2;
    }

    return score;
}

int InfinityAIPlayer::minimax(
    const bgf::Board<char>& board,
    int depth,
    int alpha,
    int beta,
    bool maximizing
) const {

    bgf::Player<char> me("AI", get_symbol(), bgf::PlayerType::HUMAN);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (board.is_win(me)) {
        return WIN_SCORE + depth;
    }

    if (board.is_win(opponent)) {
        return -WIN_SCORE - depth;
    }

    if (depth == 0) {
        return evaluate(board);
    }

    char current_symbol = maximizing ? get_symbol() : opponent_symbol();

    std::vector<bgf::Move<char>> moves =
        board.get_valid_moves(current_symbol);

    if (moves.empty()) {
        return evaluate(board);
    }

    if (maximizing) {
        int best_score = -INF;

        for (const auto& move : moves) {
            auto simulated_board = board.clone();

            if (!simulated_board || !simulated_board->update_board(move)) {
                continue;
            }

            int score = minimax(
                *simulated_board,
                depth - 1,
                alpha,
                beta,
                false
            );

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }
    else {
        int best_score = INF;

        for (const auto& move : moves) {
            auto simulated_board = board.clone();

            if (!simulated_board || !simulated_board->update_board(move)) {
                continue;
            }

            int score = minimax(
                *simulated_board,
                depth - 1,
                alpha,
                beta,
                true
            );

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> InfinityAIPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();

    if (current_board == nullptr) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves =
        current_board->get_valid_moves(get_symbol());

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -INF;
    std::optional<bgf::Move<char>> best_move;

    int alpha = -INF;
    int beta = INF;

    for (const auto& move : moves) {
        auto simulated_board = current_board->clone();

        if (!simulated_board || !simulated_board->update_board(move)) {
            continue;
        }

        int score = minimax(
            *simulated_board,
            SEARCH_DEPTH - 1,
            alpha,
            beta,
            false
        );

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }

        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

//===========Infinity UI=============
InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
InfinityConsoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<InfinityAIPlayer>(name, symbol);
        }

        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
