#include "InfinityBoard.h"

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
