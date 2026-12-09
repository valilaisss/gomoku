#include "game.h"

namespace{
    bool insideBoard(int row, int column) {
        return row >= 0 && row < BOARD_SIZE && column >= 0 && column < BOARD_SIZE;
    }

    int countNeighbors(const Game& game, int row, int column, int rowStep, int columnStep) {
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

    bool winsAt(const Game& game, int row, int column) {
        const int directions[][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (const auto& step : directions) {
            const int before = countNeighbors(game, row, column, -step[0], -step[1]);
            const int after = countNeighbors(game, row, column, step[0], step[1]);
            if (before + 1 + after >= 5) {
                return true;
            }
        }
        return false;
    }

    bool hasEmptyCell(const Game& game) {
        for (const auto& row : game.board) {
            for (int cell : row) {
                if (cell == 0) {
                    return true;
                }
            }
        }
        return false;
    }

}

MoveResult GameRules::makeMove(Game& game, int row, int column) {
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