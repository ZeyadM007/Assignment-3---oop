#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>
#include "BoardGame_Framework.h"

class SUSBoard : public bgf::Board<char> {
private:
    int s_score = 0;
    int u_score = 0;

    void update_score(const bgf::Move<char>& move);
public:
    SUSBoard();

    int get_s_score() const;
    int get_u_score() const;
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};
    
class SmartAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(const SUSBoard& sim_board, char current_symbol) const;
public:
    SmartAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_sus();