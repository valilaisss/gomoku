#include "game.h"

namespace {
    // проверяет, находятся ли координаты внутри игрового поля
    bool insideBoard(int row, int column) {
        return row >= 0 && row < BOARD_SIZE &&
               column >= 0 && column < BOARD_SIZE;
    }

    // считает количество одинаковых камней подряд
    // в заданном направлении от текущей клетки
    int countNeighbors(const Game &game, int row, int column,
                       int rowStep, int columnStep) {
        const int player = game.board[row][column];
        int count = 0;

        // переходим к соседней клетке, не учитывая начальную
        row += rowStep;
        column += columnStep;

        // продолжаем движение, пока не выйдем за пределы поля
        // или не встретим пустую клетку либо камень другого игрока
        while (insideBoard(row, column) &&
               game.board[row][column] == player) {
            ++count;
            row += rowStep;
            column += columnStep;
        }
        return count;
    }

    // проверяет, образует ли текущий камень выигрышную линию
    bool winsAt(const Game &game, int row, int column) {
        // четыре направления: горизонталь, вертикаль
        // и две диагонали
        const int directions[][2] = {
            {0, 1}, {1, 0}, {1, 1}, {1, -1}
        };

        for (const auto &step: directions) {
            // считаем одинаковые камни с обеих сторон
            // от текущей клетки
            const int before = countNeighbors(
                game, row, column, -step[0], -step[1]
            );
            const int after = countNeighbors(
                game, row, column, step[0], step[1]
            );

            // прибавляем текущий камень и проверяем,
            // получилось ли пять или больше камней подряд
            if (before + 1 + after >= 5) {
                return true;
            }
        }
        return false;
    }

    // проверяет, осталась ли на поле хотя бы одна пустая клетка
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

// выполняет ход игрока и определяет его результат
MoveResult GameRules::makeMove(Game &game, int row, int column) {
    // проверяем, не выходят ли координаты за границы поля
    if (!insideBoard(row, column)) {
        return MoveResult::OutOfBounds;
    }

    // запрещаем ставить камень в уже занятую клетку
    if (game.board[row][column] != 0) {
        return MoveResult::Occupied;
    }

    // записываем номер текущего игрока в выбранную клетку
    game.board[row][column] = game.currentPlayer;

    // сначала проверяем победу, затем ничью,
    // так как последний ход тоже может оказаться выигрышным
    if (winsAt(game, row, column)) {
        return MoveResult::Win;
    }

    if (!hasEmptyCell(game)) {
        return MoveResult::Draw;
    }

    // если игра не закончилась, передаём ход другому игроку
    if (game.currentPlayer == 1) {
        game.currentPlayer = 2;
    } else {
        game.currentPlayer = 1;
    }

    return MoveResult::Continue;
}

// проверяет корректность состояния партии перед её продолжением
bool GameRules::isPlayablePosition(const Game &game) {
    int crosses = 0;
    int circles = 0;

    // проходим по всем клеткам игрового поля
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int column = 0; column < BOARD_SIZE; ++column) {
            const int cell = game.board[row][column];

            // пропускаем пустые клетки
            if (cell == 0) {
                continue;
            }

            // отклоняем поле с недопустимыми значениями
            // или уже существующей выигрышной линией
            if ((cell != 1 && cell != 2) ||
                winsAt(game, row, column)) {
                return false;
            }

            // подсчитываем количество камней каждого игрока
            if (cell == 1) {
                ++crosses;
            } else {
                ++circles;
            }
        }
    }

    // полностью заполненное поле нельзя продолжить
    if (crosses + circles == BOARD_SIZE * BOARD_SIZE) {
        return false;
    }

    // первый игрок всегда начинает игру,
    // поэтому перед его ходом количество камней должно совпадать
    if (game.currentPlayer == 1) {
        return crosses == circles;
    }

    // перед ходом второго игрока у первого
    // должно быть на один камень больше
    if (game.currentPlayer == 2) {
        return crosses == circles + 1;
    }

    // отклоняем состояние с неизвестным номером игрока
    return false;
}

// проверяет, является ли символ пробельным
static bool isSpace(char symbol) {
    return symbol == ' ' || symbol == '\t' ||
           symbol == '\r' || symbol == '\n';
}

// посимвольно сравнивает две строки
// возвращает 0, если строки полностью совпадают
int compareText(const char *left, const char *right) {
    int index = 0;

    // пропускаем одинаковые символы до первого различия
    // или до конца строки
    while (left[index] != '\0' &&
           left[index] == right[index]) {
        ++index;
    }

    // приводим символы к unsigned char,
    // чтобы корректно сравнивать значения байтов
    return static_cast<unsigned char>(left[index]) -
           static_cast<unsigned char>(right[index]);
}

// копирует строку в другой массив с учётом его вместимости
// возвращает false, если строка не помещается
bool copyText(char *destination, int capacity,
              const char *source) {
    int length = 0;

    // определяем длину строки, не превышая вместимость массива
    while (length < capacity && source[length] != '\0') {
        ++length;
    }

    // проверяем, осталось ли место для символа конца строки
    if (length == capacity) {
        return false;
    }

    // копируем все символы вместе с завершающим '\0'
    for (int index = 0; index <= length; ++index) {
        destination[index] = source[index];
    }

    return true;
}

// удаляет пробельные символы в начале и конце строки
void trimText(char *text) {
    int start = 0;

    // находим первый непробельный символ
    while (isSpace(text[start])) {
        ++start;
    }

    int length = 0;

    // сдвигаем содержимое строки к началу массива
    while (text[start + length] != '\0') {
        text[length] = text[start + length];
        ++length;
    }

    // уменьшаем длину строки, пока в конце есть пробелы
    while (length > 0 && isSpace(text[length - 1])) {
        --length;
    }

    // устанавливаем новый конец строки
    text[length] = '\0';
}

// проверяет, соответствует ли имя игрока требованиям
bool validPlayerName(const char *name) {
    // имя не должно быть пустым, начинаться с пробела
    // или символа '/', который используется для команд
    if (name[0] == '\0' || name[0] == '/' ||
        isSpace(name[0])) {
        return false;
    }

    for (int index = 0; index < NAME_CAPACITY; ++index) {
        // при достижении конца строки проверяем,
        // что имя не заканчивается пробельным символом
        if (name[index] == '\0') {
            return !isSpace(name[index - 1]);
        }

        // приводим символ к unsigned char,
        // чтобы байты кириллицы не воспринимались
        // как отрицательные числа
        const unsigned char symbol =
            static_cast<unsigned char>(name[index]);

        // запрещаем управляющие символы, кроме табуляции,
        // а также управляющий символ с кодом 127
        if ((symbol < 32 && symbol != '\t') ||
            symbol == 127) {
            return false;
        }
    }

    // если в пределах массива не найден символ конца строки,
    // имя превышает допустимую длину
    return false;
}