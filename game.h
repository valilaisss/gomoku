#ifndef GOMOKU_GAME_H
#define GOMOKU_GAME_H

constexpr int BOARD_SIZE = 9;
constexpr int NAME_CAPACITY = 128;
constexpr int ID_LENGTH = 32;

using PlayerName = char[NAME_CAPACITY];
using GameId = char[ID_LENGTH + 1];

struct Game {
    int board[BOARD_SIZE][BOARD_SIZE]{};
    PlayerName firstPlayerName{};
    PlayerName secondPlayerName{};
    int currentPlayer = 1;
    GameId gameId{};
};

enum class MoveResult { OutOfBounds, Occupied, Continue, Win, Draw };

class GameRules {
public:
    static MoveResult makeMove(Game &game, int row, int column);

    static bool isPlayablePosition(const Game &game);
};

int compareText(const char *left, const char *right);

bool copyText(char *destination, int capacity, const char *source);

void trimText(char *text);

bool validPlayerName(const char *name);

#endif
