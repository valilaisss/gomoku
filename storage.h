#pragma once
#include "game.h"

constexpr int MAX_WINS = 1024;
// Одна строка таблицы побед.
struct ScoreEntry {
    PlayerName name{};
    int wins = 0;
};
// До одной строки на каждую учтённую победу, если победители все разные.
struct ScoreTable {
    ScoreEntry entries[MAX_WINS];
    int count = 0;
};
// Хранит партию и журнал побед в текстовых файлах.
// Операции с файлами возвращают nullptr при успехе или текст ошибки для консоли.
class GameStorage {
public:
    static bool newGameId(GameId& id);
    static const char* saveGame(const Game& game);
    static const char* loadGame(Game& game);
    static const char* recordWin(const GameId& id, const char* winner);
    static const char* loadScores(ScoreTable& scores);
};

