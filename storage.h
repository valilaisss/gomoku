#ifndef GOMOKU_STORAGE_H
#define GOMOKU_STORAGE_H

#include "game.h"

constexpr int MAX_WINS = 1024;

struct ScoreEntry {
    PlayerName name{};
    int wins = 0;
};

struct ScoreTable {
    ScoreEntry entries[MAX_WINS];
    int count = 0;
};

class GameStorage {
public:
    static bool newGameId(GameId& id);
    static const char* saveGame(const Game& game);
    static const char* loadGame(Game& game);
    static const char* recordWin(const GameId& id, const char* winner);
    static const char* loadScores(ScoreTable& scores);
};

#endif
