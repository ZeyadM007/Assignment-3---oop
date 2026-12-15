#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <deque>
#include <cstddef>
#include <iostream>
#include <limits>
#include <algorithm>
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

#pragma once

#include "Infinity_Game.h"
#include <optional>
#include <string>

class InfinityAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;

    int minimax(
        const bgf::Board<char>& board,
        int depth,
        int alpha,
        int beta,
        bool maximizing
    ) const;

    int evaluate(const bgf::Board<char>& board) const;

public:
    InfinityAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

//===========Infinity UI=============
class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
