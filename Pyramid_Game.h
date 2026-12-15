#pragma once

#include "BoardGame_Framework.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char EMPTY_CELL = ' ';
    static constexpr char INVALID = '#';
    bool is_pyramid_cell(int r, int c) const;
public:
    PyramidBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    PyramidAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};