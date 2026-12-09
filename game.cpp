#include "game.h"

namespace {
    bool insideBoard(int row, int column) {
        return row >= 0 && row < BOARD_SIZE && column >= 0 && column < BOARD_SIZE;
    }

    int countNeighbors(const Game &game, int row, int column, int rowStep, int columnStep) {
        const int player = game.board[row][column];
        int count = 0;
        row += rowStep;
        column += columnStep;
        while (insideBoard(row, column) && game.board[row][column] == player) {
            ++count;
            row += rowStep;
            column += columnStep;
        }
        return count;
    }

    bool winsAt(const Game &game, int row, int column) {
        const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (const auto &step: directions) {
            const int before = countNeighbors(game, row, column, -step[0], -step[1]);
            const int after = countNeighbors(game, row, column, step[0], step[1]);
            if (before + 1 + after >= 5) {
                return true;
            }
        }
        return false;
    }

    bool hasEmptyCell(const Game &game) {
        for (const auto &row: game.board) {
            for (int cell: row) {
                if (cell == 0) {
                    return true;
                }
            }
        }
        return false;
    }
}

MoveResult GameRules::makeMove(Game &game, int row, int column) {
    if (!insideBoard(row, column)) {
        return MoveResult::OutOfBounds;
    }
    if (game.board[row][column] != 0) {
        return MoveResult::Occupied;
    }

    game.board[row][column] = game.currentPlayer;
    if (winsAt(game, row, column)) {
        return MoveResult::Win;
    }
    if (!hasEmptyCell(game)) {
        return MoveResult::Draw;
    }
    if (game.currentPlayer == 1) {
        game.currentPlayer = 2;
    } else {
        game.currentPlayer = 1;
    }
    return MoveResult::Continue;
}

bool GameRules::isPlayablePosition(const Game &game) {
    int crosses = 0;
    int circles = 0;
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int column = 0; column < BOARD_SIZE; ++column) {
            const int cell = game.board[row][column];
            if (cell == 0) {
                continue;
            }
            if ((cell != 1 && cell != 2) || winsAt(game, row, column)) {
                return false;
            }
            if (cell == 1) {
                ++crosses;
            } else {
                ++circles;
            }
        }
    }
    if (crosses + circles == BOARD_SIZE * BOARD_SIZE) {
        return false;
    }
    if (game.currentPlayer == 1) {
        return crosses == circles;
    }
    if (game.currentPlayer == 2) {
        return crosses == circles + 1;
    }
    return false;
}

std::string trimText(const std::string &text) {
    const std::string spaces = " \t\r\n";
    const auto first = text.find_first_not_of(spaces);
    if (first == std::string::npos) {
        return "";
    }
    return text.substr(first, text.find_last_not_of(spaces) - first + 1);
}

bool validPlayerName(const std::string &name) {
    if (name.empty()) {
        return false;
    }

    if (name[0] == '/') {
        return false;
    }

    if (trimText(name) != name) {
        return false;
    }

    for (char ch: name) {
        if (ch == '\r' || ch == '\n') {
            return false;
        }
    }

    return true;
}
