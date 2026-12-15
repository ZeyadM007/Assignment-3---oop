#include "FourByFourBoard.h"
#include <cmath>
#include <iostream>
#include <limits>


FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, EMPTY_CELL) {
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    if (board[from_x][from_y] != sym || board[to_x][to_y] != EMPTY_CELL) {
        return false;
    }
   
    int dist = std::abs(to_x - from_x) + std::abs(to_y - from_y);
    if (dist != 1) {
        return false;
    }

    board[from_x][from_y] = EMPTY_CELL;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[to_x][to_y] != sym || board[from_x][from_y] != EMPTY_CELL) {
        return false;
    }

    board[to_x][to_y] = EMPTY_CELL;
    board[from_x][from_y] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                return true;
            }
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }
    return n_moves >= MAX_MOVES || get_valid_moves('X').empty() || get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    static constexpr int dr[4] = { -1, 1, 0, 0 };
    static constexpr int dc[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;

            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (in_bounds(nr, nc) && board[nr][nc] == EMPTY_CELL) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

   // AI

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourAIPlayer::evaluate(const bgf::Board<char>& sim_board, int depth) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 100 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100;

    const auto& grid = sim_board.get_board_matrix();
    char me = this->symbol;
    char opp = opponent_symbol();
    int score = 0;

    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (grid[r][c] == me) score += 2;
            else if (grid[r][c] == opp) score -= 2;
        }
    }

    auto score_line = [&](char a, char b, char c) {
        int me_cnt = (a == me) + (b == me) + (c == me);
        int opp_cnt = (a == opp) + (b == opp) + (c == opp);
        int empty_cnt = (a == ' ') + (b == ' ') + (c == ' ');

        if (me_cnt == 2 && empty_cnt == 1) score += 10;
        else if (opp_cnt == 2 && empty_cnt == 1) score -= 12;
    };

    for (int r = 0; r < 4; ++r)
        for (int c = 0; c <= 1; ++c)
            score_line(grid[r][c], grid[r][c + 1], grid[r][c + 2]);

    for (int r = 0; r <= 1; ++r)
        for (int c = 0; c < 4; ++c)
            score_line(grid[r][c], grid[r + 1][c], grid[r + 2][c]);

    for (int r = 0; r <= 1; ++r)
        for (int c = 0; c <= 1; ++c)
            score_line(grid[r][c], grid[r + 1][c + 1], grid[r + 2][c + 2]);

    for (int r = 0; r <= 1; ++r)
        for (int c = 2; c < 4; ++c)
            score_line(grid[r][c], grid[r + 1][c - 1], grid[r + 2][c - 2]);

    return score;
}

int FourByFourAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe) || sim_board.is_win(opp_probe) ||
        sim_board.is_draw(self_probe) || depth >= MAX_DEPTH) {
        return evaluate(sim_board, depth);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best);
            if (beta <= alpha) break; 
        }
        return best;
    }
}
std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;
    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

