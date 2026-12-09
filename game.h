#ifndef GOMOKU_GAME_H
#define GOMOKU_GAME_H

#include <string>

constexpr int BOARD_SIZE = 9;

struct Game {
    int board[BOARD_SIZE][BOARD_SIZE]{};
    std::string firstPlayerName;
    std::string secondPlayerName;
    int currentPlayer = 1;
    std::string gameId;
};

enum class MoveResult { OutOfBounds, Occupied, Continue, Win, Draw };

class GameRules {
public:
    static MoveResult makeMove(Game& game, int row, int column);
    static bool isPlayablePosition(const Game& game);
};

std::string trimText(const std::string& text);

bool validPlayerName(const std::string& name);

#endif
