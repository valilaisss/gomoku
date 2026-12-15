#include "console.h"
#include "storage.h"
#include <iostream>

namespace { // функции внутри используются только в этом файле

bool parseMove(const char* line, int& row, int& column) { // получаем две координаты из введенного текста
    if (line[0] < '1' || line[0] > '9') { // проверяем что первый символ является цифрой от 1 до 9
        return false; // первая координата неправильная
    }

    int index = 1; // переходим к символу после первой цифры
    if (line[index] != ' ' && line[index] != '\t') {  // проверяем что после первой цифры есть пробел или табуляция
        return false; // между координатами нет разделителя
    }
    
    // пропускаем все пробелы и табуляции между координатами
    while (line[index] == ' ' || line[index] == '\t') {
        ++index; // переходим к следующему символу
    }

    if (line[index] < '1' || line[index] > '9' // проверяем вторую цифру и убеждаемся что после нее ничего нет

        || line[index + 1] != '\0') {
        return false; // вторая координата неправильная или есть лишний текст
    }

    row = line[0] - '0'; // превращаем первую цифру из символа в число
    column = line[index] - '0'; // превращаем вторую цифру в число

    return true; // обе координаты получены правильно
}

} // конец вспомогательных функций

bool ConsoleApp::readInput(InputLine& line) { // считываем текст пользователя и проверяем не хочет ли он выйти
    while (true) { // повторяем ввод пока не получим строку или не завершим работу
        if (std::cin.getline(line, sizeof(line))) { // считываем целую строку в массив с учетом его размера
            trimText(line); // убираем лишние пробелы по краям строки
            exitRequested = compareText(line, "/exit") == 0; // проверяем команду выхода
            return !exitRequested; // возвращаем false при выходе, иначе true
        }

        // если строка слишком длинная, дочитываем ее оставшуюся часть
        while (std::cin.fail() && !std::cin.eof() && !std::cin.bad()) { 
            std::cin.clear(); // сбрасываем состояние ошибки ввода
            std::cin.getline(line, sizeof(line)); // считываем оставшуюся часть строки
        }
        
        if (std::cin.eof() || std::cin.bad()) {         // проверяем закончился ли ввод или произошла серьезная ошибка
            exitRequested = true; // сообщаем приложению что нужно завершить работу
            return false; // продолжать ввод нельзя
        }

        std::cout << "Слишком длинная строка. Повторите ввод: ";
    }
}
bool ConsoleApp::readNames() {
    PlayerName names[2]{}; // создаем два массива по 128 байт, все элементы изначально равны нулю
    InputLine line; // массив на 512 байт, в который будем записывать ввод
    for (int index = 0; index < 2; ++index) { // index = 0 для первого игрока, index = 1 для второго
        while (true) { // повторяем ввод одного имени пока оно не пройдет проверки
            const char symbol = (index == 0) ? 'X' : 'O'; // если index равен 0, записываем X, иначе O
            std::cout << "Имя игрока " << symbol << " (/menu — назад, /exit — выход): ";
            if (!readInput(line) || compareText(line, "/menu") == 0) { // если readInput вернул false или введена команда /menu
                return false; // выходим из readNames, старые имена не меняются
            }
            if (!validPlayerName(line)) { // если введенное имя не прошло проверку
                std::cout << "Введите имя длиной 1–127 байт. Символ / в начале зарезервирован для команд.\n";
            } else if (index == 1 && compareText(line, names[0]) == 0) {  // если вводим второе имя и оно совпадает с первым
                std::cout << "У игроков должны быть разные имена.\n";
            } else {
                copyText(names[index], NAME_CAPACITY, line);  // копируем символы из line в массив имени текущего игрока
                break; // выходим из while, внешний for переходит к следующему игроку
            }
        }
    }
    copyText(firstPlayerName, NAME_CAPACITY, names[0]);     // меняем имена в ConsoleApp только после того как оба имени прошли проверки
    copyText(secondPlayerName, NAME_CAPACITY, names[1]);
    std::cout << "Игроки: " << firstPlayerName << " (X), " << secondPlayerName << " (O).\n";
    return true; // оба имени записаны, можно начинать игру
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
