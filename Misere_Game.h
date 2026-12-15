#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MisereBoard : public bgf::Board<char> {
public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    [[nodiscard]] bool is_win(const bgf::Player<char>&) const override;
    [[nodiscard]] bool is_lose(const bgf::Player<char>& player) const override;
    [[nodiscard]] bool is_draw(const bgf::Player<char>& player) const override;

    [[nodiscard]] std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    [[nodiscard]] std::unique_ptr<bgf::Board<char>> clone() const override;
};

class MisereMinimaxPlayer : public bgf::Player<char> {
    [[nodiscard]] char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
