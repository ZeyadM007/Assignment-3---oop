#include "Diamond_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>

// ==================== DiamondBoard ====================

bool DiamondBoard::is_diamond_cell(int r, int c) {
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE && std::abs(r - CENTER) + std::abs(c - CENTER) <= CENTER;
}

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, INVALID) {
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (is_diamond_cell(r, c))
                board[r][c] = BLANK;
        }
    }
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (is_diamond_cell(x, y) && board[x][y] == BLANK) {
        board[x][y] = symbol;
        n_moves++;
        return true;
    }

    return false;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_diamond_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    int dr[4]{0, 1, 1, 1}, dc[4]{1, 0, 1, -1};
    bool has3[4]{false}, has4[4]{false};

    char s = player.get_symbol();
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (!is_diamond_cell(r, c) || board[r][c] != s)
                continue;

            for (int d = 0; d < 4; ++d) {
                int len = 1, nr = r + dr[d], nc = c + dc[d];

                while (len < 4 && is_diamond_cell(nr, nc) && board[nr][nc] == s) {
                    len++;
                    nr += dr[d];
                    nc += dc[d];
                }

                if (len >= 3) has3[d] = true;
                if (len >= 4) has4[d] = true;
            }
        }
    }

    for (int d3 = 0; d3 < 4; ++d3) {
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d4 != d3 && has4[d4] && has3[d3])
                return true;
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == MAX_MOVES && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondAIPlayer ====================

char DiamondAIPlayer::opponent_symbol() const {
    return this->symbol == 'X' ? 'O' : 'X';
}

void DiamondAIPlayer::order_moves(std::vector<bgf::Move<char>>& moves) {
    auto dist = [](const bgf::Move<char>& m) {
        return std::abs(m.get_x() - DiamondBoard::CENTER) +
               std::abs(m.get_y() - DiamondBoard::CENTER);
    };

    std::sort(moves.begin(), moves.end(),
              [&dist](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                  return dist(a) < dist(b);
              });
}

int DiamondAIPlayer::score_player(const bgf::Board<char>& sim_board, char s) {
    static constexpr int dr[4] = {0, 1, 1, 1};
    static constexpr int dc[4] = {1, 0, 1, -1};

    const auto& matrix = sim_board.get_board_matrix();
    const char opp = (s == 'X') ? 'O' : 'X';

    bool has3[4]{false};
    bool has4[4]{false};
    int score = 0;

    for (int r = 0; r < DiamondBoard::SIZE; ++r) {
        for (int c = 0; c < DiamondBoard::SIZE; ++c) {
            if (!DiamondBoard::is_diamond_cell(r, c)) continue;

            if (matrix[r][c] == s) {
                int dist = std::abs(r - DiamondBoard::CENTER)
                           + std::abs(c - DiamondBoard::CENTER);
                score += (DiamondBoard::CENTER - dist) * 3;
            }

            for (int d = 0; d < 4; ++d) {
                int s4 = 0, opp4 = 0;
                bool valid4 = true;
                for (int k = 0; k < 4; ++k) {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];
                    if (!DiamondBoard::is_diamond_cell(nr, nc)) {
                        valid4 = false;
                        break;
                    }
                    if (matrix[nr][nc] == s) ++s4;
                    else if (matrix[nr][nc] == opp) ++opp4;
                }
                if (valid4 && opp4 == 0) {
                    if (s4 == 4) has4[d] = true;
                    else if (s4 == 3) score += 250;
                    else if (s4 == 2) score += 35;
                    else if (s4 == 1) score += 4;
                }

                int s3 = 0, opp3 = 0;
                bool valid3 = true;
                for (int k = 0; k < 3; ++k) {
                    int nr = r + k * dr[d];
                    int nc = c + k * dc[d];
                    if (!DiamondBoard::is_diamond_cell(nr, nc)) {
                        valid3 = false;
                        break;
                    }
                    if (matrix[nr][nc] == s) ++s3;
                    else if (matrix[nr][nc] == opp) ++opp3;
                }
                if (valid3 && opp3 == 0) {
                    if (s3 == 3) has3[d] = true;
                    else if (s3 == 2) score += 50;
                    else if (s3 == 1) score += 5;
                }
            }
        }
    }

    for (int d = 0; d < 4; ++d) {
        if (has4[d]) score += 2000;
        else if (has3[d]) score += 400;
    }

    return score;
}

int DiamondAIPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    return score_player(sim_board, this->symbol)
           - score_player(sim_board, opponent_symbol());
}

int DiamondAIPlayer::alphabeta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe)) return -WIN_SCORE + depth;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate(sim_board);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        auto moves = sim_board.get_valid_moves(this->symbol);
        order_moves(moves);

        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::max(best, alphabeta(sim_board, depth + 1, alpha, beta, false));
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
        best = std::min(best, alphabeta(sim_board, depth + 1, alpha, beta, true));
        sim_board.undo_move(move);
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    order_moves(candidates);

    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();
    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(*sim_board, 1, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
            alpha = std::max(alpha, best_score);
        }
    }

    return best_move;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto createPlayer = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<DiamondAIPlayer>(name, symbol);
        }
        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };

    return {
        createPlayer("Player X", 'X'),
        createPlayer("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to " << (DiamondBoard::SIZE - 1) << "): ";

    while (!(std::cin >> x >> y) || !DiamondBoard::is_diamond_cell(x, y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a valid diamond coordinate: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
