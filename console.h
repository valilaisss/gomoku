#pragma once

#include "game.h"

using InputLine = char[512]; //максимум 511 байт текста и символ конца строки
class ConsoleApp {
public:

void run(); //запускает главное меню приложения

private:
    PlayerName firstPlayerName{};  //изначально пустое имя
    PlayerName secondPlayerName{};
    bool exitRequested = false; //запросил ли пользователь выход


    bool readInput(InputLine& line); //записывает ввод в исходный массив и возвращает статус ввода
    bool readNames();
    void play(Game& game); //работает с самой партией без копий
    void printBoard(const Game& game) const; //выводит поле, не меняя партию и данные объекта
    void showScores(); //выводит таблицу побед
};
