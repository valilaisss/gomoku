#pragma once

#include "game.h"

using InputLine = char[512];

class ConsoleApp {
public:

void run();

private:
    PlayerName firstPlayerName{};
    PlayerName secondPlayerName{};
    bool exitRequested = false;

    bool readInput(InputLine& line);
    bool readNames();
    void play(Game& game);
    void printBoard(const Game& game) const;
    void showScores();
};