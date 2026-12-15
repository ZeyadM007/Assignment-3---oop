#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    std::array<bool, 10> used_numbers{};

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalAIPlayer : public bgf::Player<int> {
    static constexpr int MAX_DEPTH = 4, WIN_SCORE = 100000;

    [[nodiscard]] int opponent_symbol() const;
    static void order_moves(std::vector<bgf::Move<int>>& moves);
    [[nodiscard]] int evaluate(const bgf::Board<int>& sim_board, bool is_maximizing) const;
    int alphabeta(bgf::Board<int>& sim_board, int depth, int max_depth, int alpha, int beta, bool is_maximizing) const;

public:
    NumericalAIPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
