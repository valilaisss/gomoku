#include "console.h"
#include "storage.h"
#include <iostream>

namespace { // функции внутри нужны только в этом файле

bool readCoordinate(const char*& cursor, int& value) {
    if (*cursor == '+') {
        ++cursor;
    }
    value = 0;
     // проверяем что первый символ является цифрой
    if (*cursor < '0' || *cursor > '9') {
        return false;
    }
    while (*cursor >= '0' && *cursor <= '9') {
        value = value * 10 + (*cursor - '0'); // собираем число из символов
        ++cursor; // переходим к следующему символу
        if (value > BOARD_SIZE) {
            return false;
        }
    }
    return value >= 1;
}
// получаем номер строки и столбца из введенного текста
bool parseMove(const char* line, int& row, int& column) {
    if (!readCoordinate(line, row) || (*line != ' ' && *line != '\t')) {
        return false;
    }
    while (*line == ' ' || *line == '\t') {
        ++line;
    }
    return readCoordinate(line, column) && *line == '\0';
}

bool containsInputNull(const InputLine& line) {
    const auto length = std::cin.gcount() - (std::cin.eof() ? 0 : 1);
    for (int index = 0; index < length; ++index) {
        if (line[index] == '\0') {
            return true;
        }
    }
    return false;
}

void discardLineRemainder(InputLine& line) {
    do {
        std::cin.clear();
        std::cin.getline(line, sizeof(line));
    } while (std::cin.fail() && !std::cin.eof() && !std::cin.bad());
}

} 

bool ConsoleApp::readInput(InputLine& line) {
    while (true) {
        if (std::cin.getline(line, sizeof(line))) {
            if (containsInputNull(line)) {
                std::cout << "В строке недопустимый символ. Повторите ввод: ";
                continue;
            }
            trimText(line);
            exitRequested = compareText(line, "/exit") == 0;
            return !exitRequested;
        }
        if (std::cin.eof() || std::cin.bad()) {
            exitRequested = true;
            return false;
        }
        discardLineRemainder(line);
        if (std::cin.eof() || std::cin.bad()) {
            exitRequested = true;
            return false;
        }
        std::cout << "Слишком длинная строка. Повторите ввод: ";
    }
}

bool ConsoleApp::readNames() {
    PlayerName names[2]{};
    InputLine line;
    for (int index = 0; index < 2; ++index) {
        while (true) {
            const char symbol = (index == 0) ? 'X' : 'O';
            std::cout << "Имя игрока " << symbol << " (/menu — назад, /exit — выход): ";
            if (!readInput(line) || compareText(line, "/menu") == 0) {
                return false;
            }
            if (!validPlayerName(line)) {
                std::cout << "Введите имя длиной 1–127 байт. Символ / в начале зарезервирован для команд.\n";
            } else if (index == 1 && compareText(line, names[0]) == 0) {
                std::cout << "У игроков должны быть разные имена.\n";
            } else {
                copyText(names[index], NAME_CAPACITY, line);
                break;
            }
        }
    }
    copyText(firstPlayerName, NAME_CAPACITY, names[0]);
    copyText(secondPlayerName, NAME_CAPACITY, names[1]);
    std::cout << "Игроки: " << firstPlayerName << " (X), " << secondPlayerName << " (O).\n";
    return true;
}

void ConsoleApp::printBoard(const Game& game) const {
    std::cout << "  ";
    for (int column = 1; column <= BOARD_SIZE; ++column) {
        std::cout << ' ' << column;
    }
    std::cout << '\n';
    for (int row = 0; row < BOARD_SIZE; ++row) {
        std::cout << row + 1 << ' ';
        for (int cell : game.board[row]) {
            if (cell == 1) {
                std::cout << " \x1b[31mX\x1b[0m";
            } else if (cell == 2) {
                std::cout << " \x1b[34mO\x1b[0m";
            } else {
                std::cout << " .";
            }
        }
        std::cout << '\n';
    }
}

void ConsoleApp::play(Game& game) {
    InputLine line;
    while (true) {
        const bool crosses = game.currentPlayer == 1;
        const char* name = crosses ? game.firstPlayerName : game.secondPlayerName;
        std::cout << "\nХодит " << name << (crosses ? " (X)\n" : " (O)\n");
        printBoard(game);
        std::cout << "/save — сохранить, /menu — в меню без сохранения, /exit — выход.\n"
                  << "Введите строку и столбец (например 3 5): ";
        if (!readInput(line) || compareText(line, "/menu") == 0) {
            return;
        }
        if (compareText(line, "/save") == 0) {
            const char* error = GameStorage::saveGame(game);
            if (error == nullptr) {
                std::cout << "Партия сохранена.\n";
            } else {
                std::cout << error << '\n';
            }
            continue;
        }
        int row = 0;
        int column = 0;
        if (!parseMove(line, row, column)) {
            std::cout << "Введите два целых числа от 1 до 9 через пробел.\n";
            continue;
        }

        const MoveResult result = GameRules::makeMove(game, row - 1, column - 1);
        if (result == MoveResult::Occupied) {
            std::cout << "Эта клетка уже занята.\n";
        } else if (result == MoveResult::Win) {
            printBoard(game);
            std::cout << "Победа: " << name << "!\n";
            const char* error = GameStorage::recordWin(game.gameId, name);
            if (error != nullptr) {
                std::cout << "Победа не записана. " << error << '\n';
            }
            return;
        } else if (result == MoveResult::Draw) {
            printBoard(game);
            std::cout << "Ничья. Поле заполнено.\n";
            return;
        }
    }
}

void ConsoleApp::showScores() {
    ScoreTable scores;
    const char* error = GameStorage::loadScores(scores);
    if (error != nullptr) {
        std::cout << error << '\n';
        return;
    }
    std::cout << "\nТаблица побед\n";
    if (scores.count == 0) {
        std::cout << "Пока нет побед.\n";
    }
    for (int index = 0; index < scores.count; ++index) {
        std::cout << index + 1 << ". " << scores.entries[index].name << " — " << scores.entries[index].wins << '\n';
    }
}

void ConsoleApp::run() {
    InputLine choice;
    while (!exitRequested) {
        std::cout << "\nГОМОКУ\n"
                  << "1 — Имена игроков\n2 — Новая игра\n3 — Загрузить\n"
                  << "4 — Таблица побед\n0 или /exit — Выход\nВыберите пункт: ";
        if (!readInput(choice) || compareText(choice, "0") == 0) {
            return;
        }
        if (compareText(choice, "1") == 0) {
            readNames();
        } else if (compareText(choice, "2") == 0) {
            if (firstPlayerName[0] == '\0' && !readNames()) {
                continue;
            }
            Game game;
            copyText(game.firstPlayerName, NAME_CAPACITY, firstPlayerName);
            copyText(game.secondPlayerName, NAME_CAPACITY, secondPlayerName);
            if (!GameStorage::newGameId(game.gameId)) {
                std::cout << "Не удалось создать номер партии.\n";
                continue;
            }
            play(game);
        } else if (compareText(choice, "3") == 0) {
            Game game;
            const char* error = GameStorage::loadGame(game);
            if (error == nullptr) {
                copyText(firstPlayerName, NAME_CAPACITY, game.firstPlayerName);
                copyText(secondPlayerName, NAME_CAPACITY, game.secondPlayerName);
                play(game);
            } else {
                std::cout << error << '\n';
            }
        } else if (compareText(choice, "4") == 0) {
            showScores();
        } else {
            std::cout << "Выберите пункт от 0 до 4.\n";
        }
    }
}
