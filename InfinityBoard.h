#pragma once

#include "BoardGame_Framework.h"
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
    std::deque<bgf::Move<char>> active_moves;
    std::vector<std::optional<bgf::Move<char>>> vanished_history;

public:
    static constexpr int SIZE = 3;
    static constexpr std::size_t MAX_ACTIVE_MOVES = 6;
    static constexpr char BLANK = ' ';

    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    [[nodiscard]] bool is_win(const bgf::Player<char>& player) const override;
    [[nodiscard]] bool is_draw(const bgf::Player<char>&) const override;

    [[nodiscard]] std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    [[nodiscard]] std::unique_ptr<bgf::Board<char>> clone() const override;

    [[nodiscard]] const std::deque<bgf::Move<char>>& get_active_moves() const;
    [[nodiscard]] std::optional<bgf::Move<char>> peek_next_vanish() const;
};
