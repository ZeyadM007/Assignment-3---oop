#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <string>
#include "BoardGame_Framework.h"

class FourInRowBoard : public bgf::Board<char> {
public:
    FourInRowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool has_four(char symbol) const;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInRowAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(const FourInRowBoard& sim_board,
                char current_symbol, int depth) const;
    int evaluate_window(const std::vector<char>& window) const;
    int evaluate_board(const FourInRowBoard& sim_board) const;
public:
    FourInRowAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_four_in_row();