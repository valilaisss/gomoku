#pragma once

// размер игрового поля и ограничения длины строк
constexpr int BOARD_SIZE = 9;
constexpr int NAME_CAPACITY = 128;
constexpr int ID_LENGTH = 32;

// массивы символов для хранения имени игрока и идентификатора партии
// в конце каждой строки предусмотрено место для символа '\0'
using PlayerName = char[NAME_CAPACITY];
using GameId = char[ID_LENGTH + 1];

// структура для хранения текущего состояния партии
struct Game {
    // игровое поле: 0 — пустая клетка, 1 — крестик, 2 — нолик
    int board[BOARD_SIZE][BOARD_SIZE]{};
    PlayerName firstPlayerName{};
    PlayerName secondPlayerName{};
    // первый игрок начинает игру
    int currentPlayer = 1;
    // уникальный идентификатор партии
    GameId gameId{};
};

// возможные результаты хода: выход за границы поля,
// занятая клетка, продолжение игры, победа или ничья
enum class MoveResult { OutOfBounds, Occupied, Continue, Win, Draw };

// класс, отвечающий за правила игры
class GameRules {
public:
    // выполняет ход игрока и возвращает его результат
    static MoveResult makeMove(Game &game, int row, int column);

    // проверяет корректность состояния партии и возможность её продолжения
    static bool isPlayablePosition(const Game &game);
};

// посимвольно сравнивает две строки, возвращает 0 при их совпадении
int compareText(const char *left, const char *right);

// копирует строку в другой массив с учётом его вместимости
bool copyText(char *destination, int capacity, const char *source);

// удаляет пробельные символы в начале и конце строки
void trimText(char *text);

// проверяет корректность имени игрока
bool validPlayerName(const char *name);