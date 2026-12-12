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

static bool isSpace(char symbol) {
    return symbol == ' ' || symbol == '\t' || symbol == '\r' || symbol == '\n';
}

int compareText(const char *left, const char *right) {
    int index = 0;
    while (left[index] != '\0' && left[index] == right[index]) {
        ++index;
    }
    return static_cast<unsigned char>(left[index]) - static_cast<unsigned char>(right[index]);
}

bool copyText(char *destination, int capacity, const char *source) {
    int length = 0;
    while (length < capacity && source[length] != '\0') {
        ++length;
    }
    if (length == capacity) {
        return false;
    }
    for (int index = 0; index <= length; ++index) {
        destination[index] = source[index];
    }
    return true;
}

void trimText(char *text) {
    int start = 0;
    while (isSpace(text[start])) {
        ++start;
    }
    int length = 0;
    while (text[start + length] != '\0') {
        text[length] = text[start + length];
        ++length;
    }
    while (length > 0 && isSpace(text[length - 1])) {
        --length;
    }
    text[length] = '\0';
}

bool validPlayerName(const char *name) {
    if (name[0] == '\0' || name[0] == '/' || isSpace(name[0])) {
        return false;
    }
    for (int index = 0; index < NAME_CAPACITY; ++index) {
        if (name[index] == '\0') {
            return !isSpace(name[index - 1]);
        }
        const unsigned char symbol = static_cast<unsigned char>(name[index]);
        if ((symbol < 32 && symbol != '\t') || symbol == 127) {
            return false;
        }
    }
    return false;
}
