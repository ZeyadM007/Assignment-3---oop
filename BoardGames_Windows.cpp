// ============================================================================
// BoardGames_Windows.cpp
// Unified Native Win32 Desktop GUI for the CS213 C++ Board Game Suite
// Architecture follows Dr. Mohammad El-Ramly's XO-Windows.cpp pattern:
//   - Direct composition with bgf::GameEngine<char> / bgf::GameEngine<int>
//   - UI pointer passed as nullptr (event-driven submit_move() + step_ai())
//   - Pure Standard C++ + Win32 API (user32.lib, gdi32.lib only)
// ============================================================================

// Include all game headers first so no Win32 macros can interfere with them.
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS.h"
#include "FourInRow.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFourBoard.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

// ==================== Control & Timer IDs ====================

constexpr int MAX_ROWS = 7;
constexpr int MAX_COLS = 7;

constexpr int ID_CELL_BASE    = 1000; // 1000 .. 1048 (r * MAX_COLS + c)
constexpr int IDC_GAME_COMBO  = 2001;
constexpr int IDC_MODE_COMBO  = 2002;
constexpr int IDC_RESET_BTN   = 2003;
constexpr int IDC_RULES_BTN   = 2004;
constexpr int IDC_STATUS_LBL  = 2005;
constexpr int IDC_INFO_LBL    = 2006;

// Game-specific option controls
constexpr int IDC_SUS_LABEL   = 2101;
constexpr int IDC_SUS_S       = 2102;
constexpr int IDC_SUS_U       = 2103;

constexpr int IDC_WORD_LABEL  = 2111;
constexpr int IDC_WORD_LETTER = 2112;
constexpr int IDC_WORD_DICT   = 2113;

constexpr int IDC_NUM_LABEL   = 2121;
constexpr int IDC_NUM_COMBO   = 2122;

constexpr UINT_PTR TIMER_AI_STEP = 3001;
constexpr UINT AI_STEP_INTERVAL_MS = 350;

// ==================== Game & Mode Enumerations ====================

enum class GameId : int {
    CLASSIC_XO = 0,
    SUS,
    FOUR_IN_ROW,
    FIVE_BY_FIVE,
    WORD_TTT,
    MISERE,
    DIAMOND,
    FOUR_BY_FOUR,
    PYRAMID,
    NUMERICAL,
    INFINITY_TTT,
    MEMORY_TTT,
    COUNT
};

enum class PlayMode : int {
    HUMAN_VS_AI = 0,
    HUMAN_VS_RANDOM,
    HUMAN_VS_HUMAN,
    AI_VS_HUMAN,
    AI_VS_AI,
    COUNT
};

static const char* GAME_NAMES[static_cast<int>(GameId::COUNT)] = {
    "Classic X-O (3x3)",
    "#1 SUS (3x3)",
    "#2 Four-in-a-Row (6x7)",
    "#3 5x5 Tic-Tac-Toe (5x5)",
    "#4 Word Tic-Tac-Toe (3x3)",
    "#5 Misere Tic-Tac-Toe (3x3)",
    "#6 Diamond Tic-Tac-Toe (7x7)",
    "#7 4x4 Tic-Tac-Toe (4x4)",
    "#8 Pyramid Tic-Tac-Toe (3x5)",
    "#9 Numerical Tic-Tac-Toe (3x3)",
    "#11 Infinity Tic-Tac-Toe (3x3)",
    "#13 Memory Tic-Tac-Toe (3x3)"
};

static const char* MODE_NAMES[static_cast<int>(PlayMode::COUNT)] = {
    "Human vs Smart AI",
    "Human vs Random Bot",
    "2 Players (Human vs Human)",
    "Smart AI vs Human (AI First)",
    "Smart AI vs Smart AI"
};

// ==================== Global State (XO-Windows Pattern) ====================

// Active game engine (char-based games use g_charGame; Numerical uses g_intGame)
std::unique_ptr<bgf::GameEngine<char>> g_charGame;
std::unique_ptr<bgf::GameEngine<int>>  g_intGame;

// Active configuration
GameId   g_currentGame = GameId::CLASSIC_XO;
PlayMode g_currentMode = PlayMode::HUMAN_VS_AI;
char     g_susP1Symbol = 'S';
bool     g_gameOverAnnounced = false;
bool     g_aiTimerActive = false;

// 4x4 Tic-Tac-Toe two-click sliding selection state
bool g_hasSelection = false;
int  g_selRow = -1;
int  g_selCol = -1;
std::string g_transientHint;

// Window & Control Handles
HWND g_hMainWnd    = nullptr;
HWND g_hGameCombo  = nullptr;
HWND g_hModeCombo  = nullptr;
HWND g_hResetBtn   = nullptr;
HWND g_hRulesBtn   = nullptr;
HWND g_hStatusLbl  = nullptr;
HWND g_hInfoLbl    = nullptr;

HWND g_hSusLabel   = nullptr;
HWND g_hSusS       = nullptr;
HWND g_hSusU       = nullptr;

HWND g_hWordLabel  = nullptr;
HWND g_hWordLetter = nullptr;
HWND g_hWordDict   = nullptr;

HWND g_hNumLabel   = nullptr;
HWND g_hNumCombo   = nullptr;

HWND g_hCells[MAX_ROWS][MAX_COLS]{};
HWND g_hColHeaders[MAX_COLS]{};

// GDI Fonts
HFONT g_fontUI          = nullptr;
HFONT g_fontStatus      = nullptr;
HFONT g_fontBoardLarge  = nullptr;
HFONT g_fontBoardMedium = nullptr;
HFONT g_fontBoardSmall  = nullptr;

// Client area layout constants
constexpr int CLIENT_W   = 640;
constexpr int CLIENT_H   = 700;
constexpr int BOARD_LEFT = 20;
constexpr int BOARD_TOP  = 176;
constexpr int BOARD_W    = 600;
constexpr int BOARD_H    = 504;

// ==================== Helper Functions ====================

bool IsNumericalGame() {
    return g_currentGame == GameId::NUMERICAL;
}

bool HasSmartAI(GameId id) {
    switch (id) {
    case GameId::FIVE_BY_FIVE:
    case GameId::WORD_TTT:
    case GameId::MEMORY_TTT:
        return false;
    default:
        return true;
    }
}

bgf::GameStatus GetActiveStatus() {
    if (IsNumericalGame()) {
        return g_intGame ? g_intGame->get_status() : bgf::GameStatus::IN_PROGRESS;
    }
    return g_charGame ? g_charGame->get_status() : bgf::GameStatus::IN_PROGRESS;
}

std::string GetActiveStatusMessage() {
    if (IsNumericalGame()) {
        return g_intGame ? g_intGame->get_status_message() : "";
    }
    return g_charGame ? g_charGame->get_status_message() : "";
}

bgf::PlayerType GetActivePlayerType() {
    if (IsNumericalGame()) {
        return g_intGame ? g_intGame->get_current_player().get_type() : bgf::PlayerType::HUMAN;
    }
    return g_charGame ? g_charGame->get_current_player().get_type() : bgf::PlayerType::HUMAN;
}

int GetActiveRows() {
    if (IsNumericalGame()) {
        return g_intGame ? g_intGame->get_board().get_rows() : 3;
    }
    return g_charGame ? g_charGame->get_board().get_rows() : 3;
}

int GetActiveCols() {
    if (IsNumericalGame()) {
        return g_intGame ? g_intGame->get_board().get_columns() : 3;
    }
    return g_charGame ? g_charGame->get_board().get_columns() : 3;
}

void StopAITimer(HWND hwnd) {
    if (g_aiTimerActive) {
        KillTimer(hwnd, TIMER_AI_STEP);
        g_aiTimerActive = false;
    }
}

void StartAITimer(HWND hwnd) {
    if (!g_aiTimerActive) {
        SetTimer(hwnd, TIMER_AI_STEP, AI_STEP_INTERVAL_MS, nullptr);
        g_aiTimerActive = true;
    }
}

// Try loading dic.txt from working directory or executable directory
bool EnsureWordDictionaryLoaded() {
    if (WordBoard::dictionary_loaded()) {
        return true;
    }
    if (WordBoard::load_dictionary("dic.txt")) {
        return true;
    }

    char exePath[MAX_PATH]{};
    DWORD len = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        std::string dir(exePath);
        size_t pos = dir.find_last_of("\\/");
        if (pos != std::string::npos) {
            dir = dir.substr(0, pos);
            if (WordBoard::load_dictionary(dir + "\\dic.txt")) {
                return true;
            }
            if (WordBoard::load_dictionary(dir + "\\..\\dic.txt")) {
                return true;
            }
        }
    }
    return false;
}

// Resolve desired player types for Player 1 and Player 2 based on PlayMode
std::pair<bgf::PlayerType, bgf::PlayerType> GetModePlayerTypes(PlayMode mode) {
    switch (mode) {
    case PlayMode::HUMAN_VS_AI:
        return { bgf::PlayerType::HUMAN, bgf::PlayerType::AI };
    case PlayMode::HUMAN_VS_RANDOM:
        return { bgf::PlayerType::HUMAN, bgf::PlayerType::RANDOM };
    case PlayMode::HUMAN_VS_HUMAN:
        return { bgf::PlayerType::HUMAN, bgf::PlayerType::HUMAN };
    case PlayMode::AI_VS_HUMAN:
        return { bgf::PlayerType::AI, bgf::PlayerType::HUMAN };
    case PlayMode::AI_VS_AI:
        return { bgf::PlayerType::AI, bgf::PlayerType::AI };
    default:
        return { bgf::PlayerType::HUMAN, bgf::PlayerType::AI };
    }
}

std::string MakePlayerName(int index, bgf::PlayerType type, const std::string& tag, bool hasSmartAI) {
    std::string prefix = (index == 0) ? "Player 1" : "Player 2";
    if (type == bgf::PlayerType::HUMAN) {
        return prefix + " (" + tag + ")";
    }
    if (type == bgf::PlayerType::AI && hasSmartAI) {
        return "Smart AI " + std::to_string(index + 1) + " (" + tag + ")";
    }
    return "Random Bot " + std::to_string(index + 1) + " (" + tag + ")";
}

std::shared_ptr<bgf::Player<char>> CreateCharPlayer(GameId id, int index, char symbol, bgf::PlayerType type) {
    std::string tag(1, symbol);
    if (id == GameId::WORD_TTT) {
        tag = (index == 0) ? "P1" : "P2";
    }
    std::string name = MakePlayerName(index, type, tag, HasSmartAI(id));

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    if (type == bgf::PlayerType::AI) {
        switch (id) {
        case GameId::CLASSIC_XO:
            return std::make_shared<XOMinimaxPlayer>(name, symbol);
        case GameId::SUS:
            return std::make_shared<SmartAIPlayer>(name, symbol);
        case GameId::FOUR_IN_ROW:
            return std::make_shared<FourInRowAIPlayer>(name, symbol);
        case GameId::MISERE:
            return std::make_shared<MisereMinimaxPlayer>(name, symbol);
        case GameId::DIAMOND:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
        case GameId::FOUR_BY_FOUR:
            return std::make_shared<FourByFourAIPlayer>(name, symbol);
        case GameId::PYRAMID:
            return std::make_shared<PyramidAIPlayer>(name, symbol);
        case GameId::INFINITY_TTT:
            return std::make_shared<InfinityAIPlayer>(name, symbol);
        case GameId::MEMORY_TTT:
            return std::make_shared<MemoryPlayer>(name, symbol);
        case GameId::FIVE_BY_FIVE:
        case GameId::WORD_TTT:
        default:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
    }

    // RANDOM
    if (id == GameId::MEMORY_TTT) {
        return std::make_shared<MemoryPlayer>(name, symbol);
    }
    return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
}

std::shared_ptr<bgf::Player<int>> CreateNumericalPlayer(int index, int parityTag, bgf::PlayerType type) {
    std::string tag = (parityTag == 1) ? "Odd" : "Even";
    std::string name = MakePlayerName(index, type, tag, true);

    if (type == bgf::PlayerType::HUMAN) {
        return std::make_shared<bgf::Player<int>>(name, parityTag, bgf::PlayerType::HUMAN);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<NumericalAIPlayer>(name, parityTag);
    }
    return std::make_shared<bgf::RandomPlayer<int>>(name, parityTag);
}

// Compute unused valid numbers for the current Numerical Tic-Tac-Toe player
std::vector<int> GetAvailableNumericalDigits() {
    std::vector<int> avail;
    if (!g_intGame) return avail;

    const auto& matrix = g_intGame->get_board().get_board_matrix();
    bool used[10]{ false };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            int v = matrix[r][c];
            if (v >= 1 && v <= 9) {
                used[v] = true;
            }
        }
    }

    bool isOdd = (g_intGame->get_current_player().get_symbol() % 2 != 0);
    for (int d = isOdd ? 1 : 2; d <= 9; d += 2) {
        if (!used[d]) {
            avail.push_back(d);
        }
    }
    return avail;
}

void RefreshNumericalCombo() {
    if (!g_hNumCombo) return;

    int prevSelectedValue = -1;
    int curSel = static_cast<int>(SendMessageA(g_hNumCombo, CB_GETCURSEL, 0, 0));
    if (curSel != CB_ERR) {
        prevSelectedValue = static_cast<int>(SendMessageA(g_hNumCombo, CB_GETITEMDATA, curSel, 0));
    }

    SendMessageA(g_hNumCombo, CB_RESETCONTENT, 0, 0);
    auto avail = GetAvailableNumericalDigits();

    int restoreIdx = 0;
    for (size_t i = 0; i < avail.size(); ++i) {
        std::string txt = std::to_string(avail[i]);
        int idx = static_cast<int>(SendMessageA(g_hNumCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(txt.c_str())));
        SendMessageA(g_hNumCombo, CB_SETITEMDATA, idx, static_cast<LPARAM>(avail[i]));
        if (avail[i] == prevSelectedValue) {
            restoreIdx = idx;
        }
    }

    if (!avail.empty()) {
        SendMessageA(g_hNumCombo, CB_SETCURSEL, restoreIdx, 0);
        EnableWindow(g_hNumCombo, GetActiveStatus() == bgf::GameStatus::IN_PROGRESS &&
                                  GetActivePlayerType() == bgf::PlayerType::HUMAN);
    } else {
        EnableWindow(g_hNumCombo, FALSE);
    }
}

int GetSelectedNumericalDigit() {
    int sel = static_cast<int>(SendMessageA(g_hNumCombo, CB_GETCURSEL, 0, 0));
    if (sel == CB_ERR) return -1;
    return static_cast<int>(SendMessageA(g_hNumCombo, CB_GETITEMDATA, sel, 0));
}

char GetSelectedWordLetter() {
    int sel = static_cast<int>(SendMessageA(g_hWordLetter, CB_GETCURSEL, 0, 0));
    if (sel < 0 || sel >= 26) return 'A';
    return static_cast<char>('A' + sel);
}

// Show/hide game-specific option controls in the top bar
void UpdateGameSpecificControlsVisibility() {
    BOOL showSus  = (g_currentGame == GameId::SUS) ? SW_SHOW : SW_HIDE;
    BOOL showWord = (g_currentGame == GameId::WORD_TTT) ? SW_SHOW : SW_HIDE;
    BOOL showNum  = (g_currentGame == GameId::NUMERICAL) ? SW_SHOW : SW_HIDE;

    ShowWindow(g_hSusLabel, showSus);
    ShowWindow(g_hSusS, showSus);
    ShowWindow(g_hSusU, showSus);

    ShowWindow(g_hWordLabel, showWord);
    ShowWindow(g_hWordLetter, showWord);
    ShowWindow(g_hWordDict, showWord);

    ShowWindow(g_hNumLabel, showNum);
    ShowWindow(g_hNumCombo, showNum);
}

// Dynamically position and size the board BUTTON grid for the active game
void LayoutBoard() {
    int rows = GetActiveRows();
    int cols = GetActiveCols();

    int cellSize = 100;
    int gap = 8;
    HFONT cellFont = g_fontBoardLarge;

    if (rows == 3 && cols == 3) {
        cellSize = 124;
        gap = 10;
        cellFont = g_fontBoardLarge;
    } else if (rows == 4 && cols == 4) {
        cellSize = 102;
        gap = 8;
        cellFont = g_fontBoardLarge;
    } else if (rows == 5 && cols == 5) {
        cellSize = 86;
        gap = 6;
        cellFont = g_fontBoardMedium;
    } else if (rows == 3 && cols == 5) {
        cellSize = 98;
        gap = 8;
        cellFont = g_fontBoardMedium;
    } else if (rows == 6 && cols == 7) {
        cellSize = 68;
        gap = 6;
        cellFont = g_fontBoardSmall;
    } else { // 7x7 Diamond
        cellSize = 62;
        gap = 5;
        cellFont = g_fontBoardSmall;
    }

    int totalW = cols * cellSize + (cols - 1) * gap;
    int totalH = rows * cellSize + (rows - 1) * gap;
    int startX = BOARD_LEFT + (BOARD_W - totalW) / 2;
    int topOffset = (g_currentGame == GameId::FOUR_IN_ROW) ? 24 : 0;
    int startY = BOARD_TOP + topOffset + (BOARD_H - topOffset - totalH) / 2;

    // Column headers (shown only for Four-in-a-Row)
    for (int c = 0; c < MAX_COLS; ++c) {
        if (g_currentGame == GameId::FOUR_IN_ROW && c < cols) {
            int x = startX + c * (cellSize + gap);
            MoveWindow(g_hColHeaders[c], x, startY - 22, cellSize, 20, TRUE);
            ShowWindow(g_hColHeaders[c], SW_SHOW);
        } else {
            ShowWindow(g_hColHeaders[c], SW_HIDE);
        }
    }

    // Position/show/hide cell buttons
    for (int r = 0; r < MAX_ROWS; ++r) {
        for (int c = 0; c < MAX_COLS; ++c) {
            HWND btn = g_hCells[r][c];
            if (r < rows && c < cols) {
                int x = startX + c * (cellSize + gap);
                int y = startY + r * (cellSize + gap);
                MoveWindow(btn, x, y, cellSize, cellSize, TRUE);
                SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(cellFont), TRUE);
            } else {
                ShowWindow(btn, SW_HIDE);
                EnableWindow(btn, FALSE);
            }
        }
    }
}

// Build helpful secondary info line (scores, rules, instructions)
std::string BuildInfoText() {
    if (!g_transientHint.empty()) {
        return g_transientHint;
    }

    std::ostringstream oss;

    if (g_currentGame == GameId::SUS && g_charGame) {
        const auto* sus = dynamic_cast<const SUSBoard*>(&g_charGame->get_board());
        if (sus) {
            char p2 = (g_susP1Symbol == 'S') ? 'U' : 'S';
            oss << "Score -> S: " << sus->get_s_score()
                << "  |  U: " << sus->get_u_score()
                << "   (P1: " << g_susP1Symbol << ", P2: " << p2 << ")"
                << "   Moves: " << sus->get_n_moves() << "/9";
        }
    } else if (g_currentGame == GameId::FIVE_BY_FIVE && g_charGame) {
        const auto* fbf = dynamic_cast<const FiveByFiveBoard*>(&g_charGame->get_board());
        if (fbf) {
            oss << "3-in-a-Row Score -> X: " << fbf->count_sequences('X')
                << "  |  O: " << fbf->count_sequences('O')
                << "   Moves: " << fbf->get_n_moves() << "/24";
            if (g_currentMode == PlayMode::HUMAN_VS_AI ||
                g_currentMode == PlayMode::AI_VS_HUMAN ||
                g_currentMode == PlayMode::AI_VS_AI) {
                oss << "  (Uses Random Bot)";
            }
        }
    } else if (g_currentGame == GameId::FOUR_IN_ROW) {
        oss << "Click any cell in columns 0-6 to drop your piece into the lowest empty slot.";
    } else if (g_currentGame == GameId::WORD_TTT) {
        if (!WordBoard::dictionary_loaded()) {
            oss << "Warning: dic.txt not found! Place dic.txt next to the executable to validate words.";
        } else {
            oss << "Pick a letter (A-Z) above and click an empty cell. First 3-letter word wins.";
            if (g_currentMode == PlayMode::HUMAN_VS_AI ||
                g_currentMode == PlayMode::AI_VS_HUMAN ||
                g_currentMode == PlayMode::AI_VS_AI) {
                oss << " (Random Bot)";
            }
        }
    } else if (g_currentGame == GameId::MISERE) {
        oss << "Inverse Tic-Tac-Toe: Avoid making 3 in a row - completing a line makes you LOSE!";
    } else if (g_currentGame == GameId::DIAMOND) {
        oss << "7x7 Diamond (25 cells): Win by completing a 3-in-a-row AND a 4-in-a-row in different directions.";
    } else if (g_currentGame == GameId::FOUR_BY_FOUR) {
        if (g_hasSelection) {
            oss << "Selected (" << g_selRow << ", " << g_selCol
                << ") - click an adjacent '+' empty cell to slide, or click another piece to switch.";
        } else {
            oss << "Click one of your pieces to select it, then click an adjacent empty square to slide.";
        }
    } else if (g_currentGame == GameId::PYRAMID) {
        oss << "3x5 Pyramid (9 cells): Align 3 marks horizontally, vertically, or along a diagonal.";
    } else if (g_currentGame == GameId::NUMERICAL && g_intGame) {
        auto avail = GetAvailableNumericalDigits();
        bool isOdd = (g_intGame->get_current_player().get_symbol() % 2 != 0);
        oss << (isOdd ? "Available Odds: " : "Available Evens: ");
        if (avail.empty()) {
            oss << "None";
        } else {
            for (size_t i = 0; i < avail.size(); ++i) {
                if (i > 0) oss << ", ";
                oss << avail[i];
            }
        }
        oss << "   |   Any line summing to 15 wins!";
    } else if (g_currentGame == GameId::INFINITY_TTT && g_charGame) {
        const auto* inf = dynamic_cast<const InfinityBoard*>(&g_charGame->get_board());
        if (inf) {
            auto nextVanish = inf->peek_next_vanish();
            if (nextVanish.has_value()) {
                oss << "6 marks active! Next move vanishes ("
                    << nextVanish->get_x() << ", " << nextVanish->get_y()
                    << ") [" << nextVanish->get_symbol() << "*].";
            } else {
                oss << "Max 6 marks on board (" << inf->get_active_moves().size()
                    << "/6 active) - oldest mark vanishes after 6 moves.";
            }
        }
    } else if (g_currentGame == GameId::MEMORY_TTT) {
        oss << "Placed marks hide as '?'! Remember where X and O are to align 3 in a row.";
        if (g_currentMode == PlayMode::HUMAN_VS_AI ||
            g_currentMode == PlayMode::AI_VS_HUMAN ||
            g_currentMode == PlayMode::AI_VS_AI) {
            oss << " (Fair Random Bot)";
        }
    } else {
        oss << "Classic 3x3 Tic-Tac-Toe - align 3 marks horizontally, vertically, or diagonally.";
    }

    return oss.str();
}

// ==================== UpdateScreen (Core View Sync) ====================

void UpdateScreen(HWND hwnd) {
    bgf::GameStatus status = GetActiveStatus();
    bool inProgress = (status == bgf::GameStatus::IN_PROGRESS);
    bool humanTurn = inProgress && (GetActivePlayerType() == bgf::PlayerType::HUMAN) && !g_aiTimerActive;

    int rows = GetActiveRows();
    int cols = GetActiveCols();

    if (IsNumericalGame() && g_intGame) {
        auto display = g_intGame->get_board().get_display_matrix();
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                HWND btn = g_hCells[r][c];
                int val = display[r][c];
                std::string label = (val == 0) ? "" : std::to_string(val);
                SetWindowTextA(btn, label.c_str());
                ShowWindow(btn, SW_SHOW);
                EnableWindow(btn, humanTurn && val == 0);
            }
        }
        RefreshNumericalCombo();
    } else if (g_charGame) {
        auto display = g_charGame->get_board().get_display_matrix();

        // Optional next-to-vanish coordinate for Infinity Tic-Tac-Toe
        std::optional<bgf::Move<char>> nextVanish;
        if (g_currentGame == GameId::INFINITY_TTT) {
            if (const auto* inf = dynamic_cast<const InfinityBoard*>(&g_charGame->get_board())) {
                nextVanish = inf->peek_next_vanish();
            }
        }

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                HWND btn = g_hCells[r][c];
                char ch = display[r][c];

                // Shaped board masking
                if (g_currentGame == GameId::PYRAMID && ch == '#') {
                    ShowWindow(btn, SW_HIDE);
                    EnableWindow(btn, FALSE);
                    continue;
                }
                if (g_currentGame == GameId::DIAMOND && !DiamondBoard::is_diamond_cell(r, c)) {
                    ShowWindow(btn, SW_HIDE);
                    EnableWindow(btn, FALSE);
                    continue;
                }

                ShowWindow(btn, SW_SHOW);

                bool isBlank = (ch == ' ') || (g_currentGame == GameId::DIAMOND && ch == DiamondBoard::BLANK);
                std::string label;

                if (g_currentGame == GameId::FOUR_BY_FOUR) {
                    if (!isBlank) {
                        if (g_hasSelection && r == g_selRow && c == g_selCol) {
                            label = "[" + std::string(1, ch) + "]";
                        } else {
                            label = std::string(1, ch);
                        }
                    } else if (g_hasSelection &&
                               (std::abs(r - g_selRow) + std::abs(c - g_selCol) == 1)) {
                        label = "+";
                    }
                    SetWindowTextA(btn, label.c_str());
                    EnableWindow(btn, humanTurn);
                } else {
                    if (!isBlank) {
                        label = std::string(1, ch);
                        if (nextVanish.has_value() &&
                            nextVanish->get_x() == r && nextVanish->get_y() == c) {
                            label += "*";
                        }
                    }
                    SetWindowTextA(btn, label.c_str());

                    if (g_currentGame == GameId::FOUR_IN_ROW) {
                        // Enable all cells in columns that still have space at row 0
                        bool colHasSpace = (display[0][c] == ' ');
                        EnableWindow(btn, humanTurn && colHasSpace);
                    } else {
                        EnableWindow(btn, humanTurn && isBlank);
                    }
                }
            }
        }
    }

    // Update Word dictionary indicator
    if (g_currentGame == GameId::WORD_TTT) {
        SetWindowTextA(g_hWordDict, WordBoard::dictionary_loaded() ? "dic.txt: OK" : "dic.txt: Missing");
        EnableWindow(g_hWordLetter, humanTurn);
    }

    // Update primary status banner
    std::string statusText;
    if (inProgress) {
        if (IsNumericalGame() && g_intGame) {
            statusText = g_intGame->get_current_player().get_name() + "'s Turn";
        } else if (g_charGame) {
            statusText = g_charGame->get_current_player().get_name() + "'s Turn";
        }
        if (g_aiTimerActive) {
            statusText += "  [AI Demo Running...]";
        }
    } else {
        statusText = "Game Over: " + GetActiveStatusMessage();
    }

    SetWindowTextA(g_hStatusLbl, statusText.c_str());
    SetWindowTextA(g_hInfoLbl, BuildInfoText().c_str());

    // Announce game over once via MessageBoxA after the board is visually refreshed
    if (!inProgress && !g_gameOverAnnounced) {
        g_gameOverAnnounced = true;
        StopAITimer(hwnd);

        std::string popup = GetActiveStatusMessage();
        if (g_currentGame == GameId::SUS && g_charGame) {
            if (const auto* sus = dynamic_cast<const SUSBoard*>(&g_charGame->get_board())) {
                popup += "\n\nFinal Score:\nS: " + std::to_string(sus->get_s_score()) +
                         "\nU: " + std::to_string(sus->get_u_score());
            }
        } else if (g_currentGame == GameId::FIVE_BY_FIVE && g_charGame) {
            if (const auto* fbf = dynamic_cast<const FiveByFiveBoard*>(&g_charGame->get_board())) {
                popup += "\n\nFinal 3-in-a-Row Sequences:\nX: " +
                         std::to_string(fbf->count_sequences('X')) +
                         "\nO: " + std::to_string(fbf->count_sequences('O'));
            }
        }

        MessageBoxA(hwnd, popup.c_str(), GAME_NAMES[static_cast<int>(g_currentGame)],
                    MB_OK | MB_ICONINFORMATION);
    }
}

// ==================== AI Execution ====================

bool ExecuteOneAIStep() {
    HCURSOR oldCursor = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    bool moved = false;
    if (IsNumericalGame() && g_intGame) {
        moved = g_intGame->step_ai();
    } else if (g_charGame) {
        moved = g_charGame->step_ai();
    }
    SetCursor(oldCursor);
    return moved;
}

// ==================== Game Initialization ====================

void StartNewGame(HWND hwnd) {
    StopAITimer(hwnd);
    g_charGame.reset();
    g_intGame.reset();
    g_hasSelection = false;
    g_selRow = -1;
    g_selCol = -1;
    g_gameOverAnnounced = false;
    g_transientHint.clear();

    auto [p1Type, p2Type] = GetModePlayerTypes(g_currentMode);

    if (g_currentGame == GameId::WORD_TTT) {
        if (!EnsureWordDictionaryLoaded()) {
            MessageBoxA(
                hwnd,
                "Could not find 'dic.txt' in the current directory or next to the executable.\n"
                "Word Tic-Tac-Toe can still accept letter placements, but 3-letter words cannot\n"
                "be validated until 'dic.txt' is placed next to the program and you click Reset.",
                "Word Dictionary Missing",
                MB_OK | MB_ICONWARNING
            );
        }
    }

    if (IsNumericalGame()) {
        auto board = std::make_shared<NumericalBoard>();
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players = {
            CreateNumericalPlayer(0, 1, p1Type),
            CreateNumericalPlayer(1, 2, p2Type)
        };
        g_intGame = std::make_unique<bgf::GameEngine<int>>(board, players, nullptr);
    } else {
        std::shared_ptr<bgf::Board<char>> board;
        char p1Sym = 'X';
        char p2Sym = 'O';

        switch (g_currentGame) {
        case GameId::CLASSIC_XO:
            board = std::make_shared<XOBoard>();
            break;
        case GameId::SUS:
            board = std::make_shared<SUSBoard>();
            p1Sym = g_susP1Symbol;
            p2Sym = (g_susP1Symbol == 'S') ? 'U' : 'S';
            break;
        case GameId::FOUR_IN_ROW:
            board = std::make_shared<FourInRowBoard>();
            break;
        case GameId::FIVE_BY_FIVE:
            board = std::make_shared<FiveByFiveBoard>();
            break;
        case GameId::WORD_TTT:
            board = std::make_shared<WordBoard>();
            break;
        case GameId::MISERE:
            board = std::make_shared<MisereBoard>();
            break;
        case GameId::DIAMOND:
            board = std::make_shared<DiamondBoard>();
            break;
        case GameId::FOUR_BY_FOUR:
            board = std::make_shared<FourByFourBoard>();
            break;
        case GameId::PYRAMID:
            board = std::make_shared<PyramidBoard>();
            break;
        case GameId::INFINITY_TTT:
            board = std::make_shared<InfinityBoard>();
            break;
        case GameId::MEMORY_TTT:
            board = std::make_shared<MemoryBoard>();
            break;
        default:
            board = std::make_shared<XOBoard>();
            break;
        }

        std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
            CreateCharPlayer(g_currentGame, 0, p1Sym, p1Type),
            CreateCharPlayer(g_currentGame, 1, p2Sym, p2Type)
        };
        g_charGame = std::make_unique<bgf::GameEngine<char>>(board, players, nullptr);
    }

    UpdateGameSpecificControlsVisibility();
    LayoutBoard();
    UpdateScreen(hwnd);

    // Handle AI starting first or AI vs AI mode
    if (g_currentMode == PlayMode::AI_VS_AI) {
        StartAITimer(hwnd);
        UpdateScreen(hwnd);
    } else if (GetActiveStatus() == bgf::GameStatus::IN_PROGRESS &&
               GetActivePlayerType() != bgf::PlayerType::HUMAN) {
        UpdateWindow(hwnd);
        ExecuteOneAIStep();
        UpdateScreen(hwnd);
    }
}

// ==================== Human Cell Click Handler ====================

void HandleCellClick(HWND hwnd, int r, int c) {
    if (GetActiveStatus() != bgf::GameStatus::IN_PROGRESS) return;
    if (GetActivePlayerType() != bgf::PlayerType::HUMAN) return;

    g_transientHint.clear();
    bool moveAccepted = false;

    if (IsNumericalGame() && g_intGame) {
        int digit = GetSelectedNumericalDigit();
        if (digit < 1 || digit > 9) {
            g_transientHint = "Please select a valid unused number from the dropdown first.";
            UpdateScreen(hwnd);
            return;
        }
        moveAccepted = g_intGame->submit_move(bgf::Move<int>(r, c, digit));
        if (!moveAccepted) {
            g_transientHint = "Invalid move - choose an empty cell and an unused valid number.";
        }
    } else if (g_charGame) {
        char sym = g_charGame->get_current_player().get_symbol();

        if (g_currentGame == GameId::FOUR_BY_FOUR) {
            const auto& matrix = g_charGame->get_board().get_board_matrix();
            char clicked = matrix[r][c];

            if (!g_hasSelection) {
                if (clicked == sym) {
                    g_hasSelection = true;
                    g_selRow = r;
                    g_selCol = c;
                } else {
                    g_transientHint = std::string("Select one of your own '") + sym + "' pieces first.";
                }
                UpdateScreen(hwnd);
                return;
            }

            // Already have a selected piece
            if (r == g_selRow && c == g_selCol) {
                // Clicking selected piece again cancels selection
                g_hasSelection = false;
                g_selRow = -1;
                g_selCol = -1;
                UpdateScreen(hwnd);
                return;
            }

            if (clicked == sym) {
                // Switch selection to another own piece
                g_selRow = r;
                g_selCol = c;
                UpdateScreen(hwnd);
                return;
            }

            // Attempt sliding move from (g_selRow, g_selCol) to (r, c)
            moveAccepted = g_charGame->submit_move(bgf::Move<char>(r, c, sym, g_selRow, g_selCol));
            if (moveAccepted) {
                g_hasSelection = false;
                g_selRow = -1;
                g_selCol = -1;
            } else {
                g_transientHint = "Target must be an empty cell adjacent horizontally or vertically.";
                UpdateScreen(hwnd);
                return;
            }
        } else if (g_currentGame == GameId::FOUR_IN_ROW) {
            // FourInRowBoard::update_board uses column (move.get_y()) and drops to lowest empty row
            moveAccepted = g_charGame->submit_move(bgf::Move<char>(0, c, sym));
            if (!moveAccepted) {
                g_transientHint = "That column is full! Choose another column.";
            }
        } else if (g_currentGame == GameId::WORD_TTT) {
            char letter = GetSelectedWordLetter();
            moveAccepted = g_charGame->submit_move(bgf::Move<char>(r, c, letter));
            if (!moveAccepted) {
                g_transientHint = "Choose an empty cell and a letter A-Z.";
            }
        } else {
            // Standard placement games: Classic XO, SUS, 5x5, Misere, Diamond, Pyramid, Infinity, Memory
            moveAccepted = g_charGame->submit_move(bgf::Move<char>(r, c, sym));
            if (!moveAccepted) {
                g_transientHint = "Invalid move - click an empty playable square.";
            }
        }
    }

    UpdateScreen(hwnd);

    // If human move succeeded and next player is AI/Random, immediately run step_ai()
    if (moveAccepted &&
        GetActiveStatus() == bgf::GameStatus::IN_PROGRESS &&
        GetActivePlayerType() != bgf::PlayerType::HUMAN) {
        UpdateWindow(hwnd); // Paint human move immediately before AI thinks
        ExecuteOneAIStep();
        UpdateScreen(hwnd);
    }
}

// ==================== Rules Popup ====================

void ShowGameRules(HWND hwnd) {
    const char* rules = "";
    switch (g_currentGame) {
    case GameId::CLASSIC_XO:
        rules = "Classic X-O (3x3):\n"
                "Players alternate placing X and O on a 3x3 grid.\n"
                "First player to get 3 in a row (row, column, or diagonal) wins.";
        break;
    case GameId::SUS:
        rules = "#1 SUS (3x3):\n"
                "Player 1 chooses letter 'S' or 'U'; Player 2 gets the other letter.\n"
                "Each move that completes an 'S-U-S' sequence (horizontal, vertical, or diagonal)\n"
                "scores a point for the player who placed that letter.\n"
                "After all 9 cells are filled, the highest score wins!";
        break;
    case GameId::FOUR_IN_ROW:
        rules = "#2 Four-in-a-Row (6x7):\n"
                "Click any cell in a column (0-6) to drop your piece into the lowest empty row.\n"
                "First player to connect 4 of their marks horizontally, vertically, or diagonally wins.";
        break;
    case GameId::FIVE_BY_FIVE:
        rules = "#3 5x5 Tic-Tac-Toe (5x5):\n"
                "Players take turns placing X and O until 24 moves are played (1 square stays empty).\n"
                "The player with the most 3-in-a-row sequences wins!";
        break;
    case GameId::WORD_TTT:
        rules = "#4 Word Tic-Tac-Toe (3x3):\n"
                "Select any letter A-Z from the dropdown and click an empty cell.\n"
                "The first player to complete a valid 3-letter word from dic.txt\n"
                "(forwards or backwards, horizontally, vertically, or diagonally) wins!";
        break;
    case GameId::MISERE:
        rules = "#5 Misere Tic-Tac-Toe (3x3):\n"
                "Inverse Tic-Tac-Toe! Avoid getting 3 of your own marks in a row.\n"
                "If you complete 3 in a row, you LOSE and your opponent wins.";
        break;
    case GameId::DIAMOND:
        rules = "#6 Diamond Tic-Tac-Toe (7x7 Diamond, 25 cells):\n"
                "To win, you must simultaneously have at least one line of 3 AND\n"
                "one line of 4 of your marks in two DIFFERENT directions\n"
                "(horizontal, vertical, main diagonal, anti-diagonal).";
        break;
    case GameId::FOUR_BY_FOUR:
        rules = "#7 4x4 Tic-Tac-Toe (Piece-Sliding):\n"
                "Each player starts with 4 pieces on opposite edges.\n"
                "Step 1: Click one of your pieces to select it (highlighted as [X] or [O]).\n"
                "Step 2: Click an adjacent empty square (marked '+') to slide it.\n"
                "First player to align 3 of their pieces in a row wins!";
        break;
    case GameId::PYRAMID:
        rules = "#8 Pyramid Tic-Tac-Toe (3x5 Pyramid, 9 cells):\n"
                "Play on the 9 pyramid-shaped cells (1 on top, 3 middle, 5 bottom).\n"
                "First player to align 3 marks horizontally, vertically, or diagonally wins.";
        break;
    case GameId::NUMERICAL:
        rules = "#9 Numerical Tic-Tac-Toe (3x3):\n"
                "Player 1 uses odd numbers {1, 3, 5, 7, 9}; Player 2 uses even numbers {2, 4, 6, 8}.\n"
                "Each number can be used only once. Pick a number from the dropdown and click a cell.\n"
                "First player to complete any row, column, or diagonal summing to 15 wins!";
        break;
    case GameId::INFINITY_TTT:
        rules = "#11 Infinity Tic-Tac-Toe (3x3):\n"
                "Only 6 marks remain on the board at once!\n"
                "Once 6 marks are placed, each new move causes the oldest mark (marked with '*') to vanish.\n"
                "First player to get 3 in a row wins!";
        break;
    case GameId::MEMORY_TTT:
        rules = "#13 Memory Tic-Tac-Toe (3x3):\n"
                "Placed marks immediately become hidden as '?' on the board!\n"
                "Remember where both players moved and be the first to form 3 in a row.";
        break;
    default:
        break;
    }

    MessageBoxA(hwnd, rules, GAME_NAMES[static_cast<int>(g_currentGame)], MB_OK | MB_ICONINFORMATION);
}

// ==================== Win32 Window Procedure ====================

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        g_hMainWnd = hwnd;

        // Create clean native fonts
        g_fontUI = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_fontStatus = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_fontBoardLarge = CreateFontA(34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_fontBoardMedium = CreateFontA(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_fontBoardSmall = CreateFontA(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        auto setUIFont = [](HWND h) {
            SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        };

        // Row 1: Game selector + New Game / Reset + Rules
        HWND hGameLbl = CreateWindowA("STATIC", "Game:", WS_VISIBLE | WS_CHILD,
            16, 18, 48, 22, hwnd, nullptr, nullptr, nullptr);
        setUIFont(hGameLbl);

        g_hGameCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
            68, 14, 272, 340, hwnd, reinterpret_cast<HMENU>(IDC_GAME_COMBO), nullptr, nullptr);
        setUIFont(g_hGameCombo);
        for (int i = 0; i < static_cast<int>(GameId::COUNT); ++i) {
            SendMessageA(g_hGameCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(GAME_NAMES[i]));
        }
        SendMessageA(g_hGameCombo, CB_SETCURSEL, 0, 0);

        g_hResetBtn = CreateWindowA("BUTTON", "New Game / Reset",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
            352, 13, 152, 28, hwnd, reinterpret_cast<HMENU>(IDC_RESET_BTN), nullptr, nullptr);
        setUIFont(g_hResetBtn);

        g_hRulesBtn = CreateWindowA("BUTTON", "Game Rules",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
            514, 13, 110, 28, hwnd, reinterpret_cast<HMENU>(IDC_RULES_BTN), nullptr, nullptr);
        setUIFont(g_hRulesBtn);

        // Row 2: Mode selector + Game-specific controls
        HWND hModeLbl = CreateWindowA("STATIC", "Mode:", WS_VISIBLE | WS_CHILD,
            16, 54, 48, 22, hwnd, nullptr, nullptr, nullptr);
        setUIFont(hModeLbl);

        g_hModeCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_TABSTOP,
            68, 50, 272, 200, hwnd, reinterpret_cast<HMENU>(IDC_MODE_COMBO), nullptr, nullptr);
        setUIFont(g_hModeCombo);
        for (int i = 0; i < static_cast<int>(PlayMode::COUNT); ++i) {
            SendMessageA(g_hModeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(MODE_NAMES[i]));
        }
        SendMessageA(g_hModeCombo, CB_SETCURSEL, 0, 0);

        // SUS-specific controls (Player 1 symbol selector: S or U)
        g_hSusLabel = CreateWindowA("STATIC", "P1 Letter:", WS_CHILD,
            352, 54, 70, 22, hwnd, reinterpret_cast<HMENU>(IDC_SUS_LABEL), nullptr, nullptr);
        setUIFont(g_hSusLabel);

        g_hSusS = CreateWindowA("BUTTON", "S",
            WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP,
            426, 52, 40, 24, hwnd, reinterpret_cast<HMENU>(IDC_SUS_S), nullptr, nullptr);
        setUIFont(g_hSusS);

        g_hSusU = CreateWindowA("BUTTON", "U",
            WS_CHILD | BS_AUTORADIOBUTTON,
            472, 52, 40, 24, hwnd, reinterpret_cast<HMENU>(IDC_SUS_U), nullptr, nullptr);
        setUIFont(g_hSusU);
        SendMessageA(g_hSusS, BM_SETCHECK, BST_CHECKED, 0);

        // Word-specific controls (Letter A-Z selector + dictionary status)
        g_hWordLabel = CreateWindowA("STATIC", "Letter:", WS_CHILD,
            352, 54, 52, 22, hwnd, reinterpret_cast<HMENU>(IDC_WORD_LABEL), nullptr, nullptr);
        setUIFont(g_hWordLabel);

        g_hWordLetter = CreateWindowA("COMBOBOX", "",
            WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
            408, 50, 62, 260, hwnd, reinterpret_cast<HMENU>(IDC_WORD_LETTER), nullptr, nullptr);
        setUIFont(g_hWordLetter);
        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            char buf[2] = { ch, '\0' };
            SendMessageA(g_hWordLetter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(buf));
        }
        SendMessageA(g_hWordLetter, CB_SETCURSEL, 0, 0);

        g_hWordDict = CreateWindowA("STATIC", "", WS_CHILD,
            480, 54, 144, 22, hwnd, reinterpret_cast<HMENU>(IDC_WORD_DICT), nullptr, nullptr);
        setUIFont(g_hWordDict);

        // Numerical-specific controls (Available digit selector)
        g_hNumLabel = CreateWindowA("STATIC", "Number:", WS_CHILD,
            352, 54, 66, 22, hwnd, reinterpret_cast<HMENU>(IDC_NUM_LABEL), nullptr, nullptr);
        setUIFont(g_hNumLabel);

        g_hNumCombo = CreateWindowA("COMBOBOX", "",
            WS_CHILD | CBS_DROPDOWNLIST | WS_TABSTOP,
            422, 50, 84, 200, hwnd, reinterpret_cast<HMENU>(IDC_NUM_COMBO), nullptr, nullptr);
        setUIFont(g_hNumCombo);

        // Horizontal divider line
        CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_ETCHEDHORZ,
            16, 88, CLIENT_W - 32, 2, hwnd, nullptr, nullptr, nullptr);

        // Status & Score/Instructions Banner
        g_hStatusLbl = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            16, 98, CLIENT_W - 32, 26, hwnd, reinterpret_cast<HMENU>(IDC_STATUS_LBL), nullptr, nullptr);
        SendMessageA(g_hStatusLbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontStatus), TRUE);

        g_hInfoLbl = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            16, 128, CLIENT_W - 32, 38, hwnd, reinterpret_cast<HMENU>(IDC_INFO_LBL), nullptr, nullptr);
        setUIFont(g_hInfoLbl);

        // Column headers for Four-in-a-Row
        for (int c = 0; c < MAX_COLS; ++c) {
            std::string colText = "Col " + std::to_string(c);
            g_hColHeaders[c] = CreateWindowA("STATIC", colText.c_str(),
                WS_CHILD | SS_CENTER, 0, 0, 50, 20, hwnd, nullptr, nullptr, nullptr);
            setUIFont(g_hColHeaders[c]);
        }

        // Pre-create 7x7 pool of board BUTTON controls (shown/hidden dynamically per game)
        for (int r = 0; r < MAX_ROWS; ++r) {
            for (int c = 0; c < MAX_COLS; ++c) {
                int id = ID_CELL_BASE + r * MAX_COLS + c;
                g_hCells[r][c] = CreateWindowA(
                    "BUTTON", "",
                    WS_CHILD | BS_PUSHBUTTON,
                    0, 0, 60, 60,
                    hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                    nullptr,
                    nullptr
                );
            }
        }

        StartNewGame(hwnd);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int notify = HIWORD(wParam);

        if (id == IDC_GAME_COMBO && notify == CBN_SELCHANGE) {
            int sel = static_cast<int>(SendMessageA(g_hGameCombo, CB_GETCURSEL, 0, 0));
            if (sel >= 0 && sel < static_cast<int>(GameId::COUNT)) {
                g_currentGame = static_cast<GameId>(sel);
                StartNewGame(hwnd);
            }
            return 0;
        }

        if (id == IDC_MODE_COMBO && notify == CBN_SELCHANGE) {
            int sel = static_cast<int>(SendMessageA(g_hModeCombo, CB_GETCURSEL, 0, 0));
            if (sel >= 0 && sel < static_cast<int>(PlayMode::COUNT)) {
                g_currentMode = static_cast<PlayMode>(sel);
                StartNewGame(hwnd);
            }
            return 0;
        }

        if (id == IDC_RESET_BTN && notify == BN_CLICKED) {
            StartNewGame(hwnd);
            return 0;
        }

        if (id == IDC_RULES_BTN && notify == BN_CLICKED) {
            ShowGameRules(hwnd);
            return 0;
        }

        if ((id == IDC_SUS_S || id == IDC_SUS_U) && notify == BN_CLICKED) {
            char chosen = (id == IDC_SUS_S) ? 'S' : 'U';
            if (chosen != g_susP1Symbol) {
                g_susP1Symbol = chosen;
                if (g_currentGame == GameId::SUS) {
                    StartNewGame(hwnd);
                }
            }
            return 0;
        }

        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + MAX_ROWS * MAX_COLS && notify == BN_CLICKED) {
            int offset = id - ID_CELL_BASE;
            int r = offset / MAX_COLS;
            int c = offset % MAX_COLS;
            HandleCellClick(hwnd, r, c);
            return 0;
        }

        return 0;
    }

    case WM_TIMER: {
        if (wParam == TIMER_AI_STEP) {
            if (GetActiveStatus() == bgf::GameStatus::IN_PROGRESS &&
                GetActivePlayerType() != bgf::PlayerType::HUMAN) {
                if (!ExecuteOneAIStep()) {
                    StopAITimer(hwnd);
                }
                UpdateScreen(hwnd);
            } else {
                StopAITimer(hwnd);
                UpdateScreen(hwnd);
            }
            return 0;
        }
        return 0;
    }

    case WM_DESTROY: {
        StopAITimer(hwnd);
        if (g_fontUI)          DeleteObject(g_fontUI);
        if (g_fontStatus)      DeleteObject(g_fontStatus);
        if (g_fontBoardLarge)  DeleteObject(g_fontBoardLarge);
        if (g_fontBoardMedium) DeleteObject(g_fontBoardMedium);
        if (g_fontBoardSmall)  DeleteObject(g_fontBoardSmall);
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

// ==================== WinMain Entry Point ====================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* CLASS_NAME = "CS213BoardGameSuiteWindow";

    WNDCLASSA wc{};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassA(&wc)) {
        MessageBoxA(nullptr, "Failed to register window class.", "Startup Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{ 0, 0, CLIENT_W, CLIENT_H };
    AdjustWindowRect(&rc, style, FALSE);

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = std::max(0, (screenW - winW) / 2);
    int posY = std::max(0, (screenH - winH) / 2);

    HWND hwnd = CreateWindowA(
        CLASS_NAME,
        "CS213 Board Game Suite - Win32 Desktop GUI",
        style,
        posX, posY, winW, winH,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) {
        MessageBoxA(nullptr, "Failed to create main window.", "Startup Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return static_cast<int>(msg.wParam);
}
