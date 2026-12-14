#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

// ==================== WordBoard ====================

std::unordered_set<std::string>& WordBoard::dictionary() {
    static std::unordered_set<std::string> words;
    return words;
}

bool WordBoard::load_dictionary(const std::string& path) {
    std::ifstream file(path);
    if (!file) return false;

    dictionary().clear();
    std::string word;
    while (file >> word) {
        
        if (word.size() != 3) continue;
        for (char& ch : word) {
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
        dictionary().insert(word);
    }
    return !dictionary().empty();
}

bool WordBoard::dictionary_loaded() {
    return !dictionary().empty();
}

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool WordBoard::is_word(const std::string& text) const {
    if (dictionary().count(text)) return true;

    if (ALLOW_REVERSED) {
        std::string reversed(text.rbegin(), text.rend());
        return dictionary().count(reversed) > 0;
    }
    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    unsigned char letter = static_cast<unsigned char>(move.get_symbol());

 
    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(letter)) {
        return false;
    }

    board[x][y] = static_cast<char>(std::toupper(letter));
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}


bool WordBoard::is_win(const bgf::Player<char>&) const {
    auto check = [this](int r1, int c1, int r2, int c2, int r3, int c3) {
        char a = board[r1][c1], b = board[r2][c2], c = board[r3][c3];
        if (a == BLANK || b == BLANK || c == BLANK) return false;
        return is_word(std::string{ a, b, c });
        };

    for (int i = 0; i < 3; ++i) {
        if (check(i, 0, i, 1, i, 2) || check(0, i, 1, i, 2, i)) {
            return true;
        }
    }
    return check(0, 0, 1, 1, 2, 2) || check(0, 2, 1, 1, 2, 0);
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) continue;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                moves.emplace_back(i, j, letter);
            }
        }
    }
    return moves;
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        while (type == bgf::PlayerType::AI) {
            display_message("Smart AI isn't available for this game.");
            type = prompt_player_type(label);
        }

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row, column (0 to 2) and a letter: ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
        !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, column (0-2) and a letter: ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}

// ==================== play_word_tictactoe ====================

void play_word_tictactoe() {
    if (!WordBoard::dictionary_loaded() && !WordBoard::load_dictionary("dic.txt")) {
        std::cout << "Could not open dic.txt. Put it next to the program and try again.\n";
        return;
    }

    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    ui->display_message("\nWord Tic-Tac-Toe: place letters, first valid 3-letter word wins.");

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
