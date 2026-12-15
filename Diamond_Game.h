#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr int SIZE = 7, CENTER = SIZE / 2, MAX_MOVES = 25;
    static constexpr char BLANK = '.', INVALID = ' ';

    [[nodiscard]] static bool is_diamond_cell(int r, int c);

    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    [[nodiscard]] bool is_win(const bgf::Player<char>& player) const override;
    [[nodiscard]] bool is_draw(const bgf::Player<char>& player) const override;

    [[nodiscard]] std::unique_ptr<bgf::Board<char>> clone() const override;
    [[nodiscard]] std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondAIPlayer : public bgf::Player<char> {
    static constexpr int MAX_DEPTH = 4, WIN_SCORE = 100000;

    [[nodiscard]] char opponent_symbol() const;
    static void order_moves(std::vector<bgf::Move<char>>& moves);
    static int score_player(const bgf::Board<char>& sim_board, char s);
    [[nodiscard]] int evaluate(const bgf::Board<char>& sim_board) const;
    int alphabeta(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
