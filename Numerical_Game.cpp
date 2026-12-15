#include "Numerical_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>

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

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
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

// ==================== NumericalAIPlayer ====================

int NumericalAIPlayer::opponent_symbol() const {
    return (this->symbol % 2 != 0) ? 2 : 1;
}

void NumericalAIPlayer::order_moves(std::vector<bgf::Move<int>>& moves) {
    auto priority = [](const bgf::Move<int>& m) {
        int x = m.get_x();
        int y = m.get_y();
        int pos_score = (x == 1 && y == 1) ? 0 : ((x != 1 && y != 1) ? 1 : 2);
        return pos_score * 10 + std::abs(m.get_symbol() - 5);
    };

    std::sort(moves.begin(), moves.end(),
              [&priority](const bgf::Move<int>& a, const bgf::Move<int>& b) {
                  return priority(a) < priority(b);
              });
}

int NumericalAIPlayer::evaluate(const bgf::Board<int>& sim_board, bool is_maximizing) const {
    static constexpr int LINES[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    const auto& matrix = sim_board.get_board_matrix();
    bool used[10]{false};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (matrix[r][c] >= 1 && matrix[r][c] <= 9) {
                used[matrix[r][c]] = true;
            }
        }
    }

    const bool self_odd = (this->symbol % 2 != 0);
    int self_threats = 0;
    int opp_threats = 0;
    int score = 0;

    for (const auto& line : LINES) {
        int sum = 0;
        int filled = 0;
        for (const auto& cell : line) {
            int val = matrix[cell[0]][cell[1]];
            if (val != 0) {
                sum += val;
                ++filled;
            }
        }

        if (filled == 2) {
            int need = 15 - sum;
            if (need >= 1 && need <= 9 && !used[need]) {
                bool self_owns = ((need % 2 != 0) == self_odd);
                if (self_owns) {
                    ++self_threats;
                    score += is_maximizing ? 600 : 150;
                } else {
                    ++opp_threats;
                    score -= is_maximizing ? 150 : 600;
                }
            }
        } else if (filled == 1) {
            int target = 15 - sum;
            int self_pairs = 0;
            int opp_pairs = 0;
            for (int a = 1; a <= 9; ++a) {
                if (used[a]) continue;
                int b = target - a;
                if (b <= a || b < 1 || b > 9 || used[b]) continue;
                if ((a % 2 != 0) != (b % 2 != 0)) {
                    ++self_pairs;
                    ++opp_pairs;
                } else if ((a % 2 != 0) == self_odd) {
                    ++self_pairs;
                } else {
                    ++opp_pairs;
                }
            }
            score += (self_pairs - opp_pairs) * 15;
        }
    }

    if (self_threats >= 2) score += 800;
    if (opp_threats >= 2) score -= 800;

    if (matrix[1][1] != 0) {
        bool center_self = ((matrix[1][1] % 2 != 0) == self_odd);
        score += center_self ? 10 : -10;
    }

    return score;
}

int NumericalAIPlayer::alphabeta(bgf::Board<int>& sim_board, int depth, int max_depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<int> probe(this->name, this->symbol, bgf::PlayerType::AI);

    if (sim_board.is_win(probe)) {
        return is_maximizing ? (-WIN_SCORE + depth) : (WIN_SCORE - depth);
    }
    if (sim_board.is_draw(probe)) return 0;
    if (depth >= max_depth) return evaluate(sim_board, is_maximizing);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        auto moves = sim_board.get_valid_moves(this->symbol);
        order_moves(moves);

        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::max(best, alphabeta(sim_board, depth + 1, max_depth, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    auto moves = sim_board.get_valid_moves(opponent_symbol());
    order_moves(moves);

    for (const auto& move : moves) {
        sim_board.update_board(move);
        best = std::min(best, alphabeta(sim_board, depth + 1, max_depth, alpha, beta, true));
        sim_board.undo_move(move);
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

NumericalAIPlayer::NumericalAIPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<int>> NumericalAIPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    order_moves(candidates);

    int max_depth = (candidates.size() <= 18) ? 9 : MAX_DEPTH;
    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();
    int best_score = std::numeric_limits<int>::min();
    bgf::Move<int> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(*sim_board, 1, max_depth, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
            alpha = std::max(alpha, best_score);
        }
    }

    return best_move;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto createPlayer = [this](const std::string& label, int tag) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<NumericalAIPlayer>(name, tag);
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
