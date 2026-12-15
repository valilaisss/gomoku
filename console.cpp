#include "console.h"
#include "storage.h"
#include <iostream>

namespace { // ограничиваем использование вспомогательной функции этим файлом

// разбираем введенный текст и записываем координаты в row и column по ссылке
// возвращаем true только если обе координаты введены правильно
bool parseMove(const char* line, int& row, int& column) { 
    if (line[0] < '1' || line[0] > '9') { 
        return false;
    }

    int index = 1; // переходим к символу после первой цифры
    if (line[index] != ' ' && line[index] != '\t') {  // проверяем что после первой цифры есть пробел или табуляция
        return false;
    }
    
    // пропускаем все пробелы и табуляции между координатами
    while (line[index] == ' ' || line[index] == '\t') {
        ++index; // переходим к следующему символу
    }
// проверяем вторую цифру и отсутствие лишних символов после нее
    if (line[index] < '1' || line[index] > '9' 
        || line[index + 1] != '\0') {
        return false;
    }

    row = line[0] - '0'; // превращаем первую цифру из символа в число
    column = line[index] - '0'; 

    return true; 
}

}
// считываем текст пользователя и проверяем команду выхода
// передаем массив по ссылке чтобы сохранить его размер и записывать данные в оригинал
bool ConsoleApp::readInput(InputLine& line) { 
    while (true) { // повторяем ввод пока не получим строку или не завершим работу
        if (std::cin.getline(line, sizeof(line))) { // считываем целую строку в массив с учетом его размера
            trimText(line);
            exitRequested = compareText(line, "/exit") == 0; // проверяем команду выхода
            return !exitRequested;
        }

        // если строка слишком длинная, дочитываем ее оставшуюся часть
        while (std::cin.fail() && !std::cin.eof() && !std::cin.bad()) { 
            std::cin.clear(); // сбрасываем состояние ошибки ввода
            std::cin.getline(line, sizeof(line)); // считываем оставшуюся часть строки
        }
        
        if (std::cin.eof() || std::cin.bad()) { // проверяем закончился ли ввод или произошла серьезная ошибка
            exitRequested = true; // сообщаем приложению что нужно завершить работу
            return false; // продолжать ввод нельзя
        }

        std::cout << "Слишком длинная строка. Повторите ввод: ";
    }
}
// по очереди запрашиваем два разных допустимых имени
bool ConsoleApp::readNames() {
    PlayerName names[2]{}; // временно храним имена чтобы не менять старые при отмене ввода
    InputLine line; // массив на 512 байт, в который будем записывать ввод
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
                copyText(names[index], NAME_CAPACITY, line);  // копируем символы из line в массив имени текущего игрока
                break;
            }
        }
    }
    copyText(firstPlayerName, NAME_CAPACITY, names[0]); // меняем имена в ConsoleApp только после того как оба имени прошли проверки
    copyText(secondPlayerName, NAME_CAPACITY, names[1]);
    std::cout << "Игроки: " << firstPlayerName << " (X), " << secondPlayerName << " (O).\n";
    return true;
}

// выводим игровое поле с номерами строк и столбцов
// не изменяем ни состояние партии, ни атрибуты класса
void ConsoleApp::printBoard(const Game& game) const {
    std::cout << "  "; // оставляем место для номеров строк
    for (int column = 1; column <= BOARD_SIZE; ++column) {
        std::cout << ' ' << column;
    }
    std::cout << '\n';
    for (int row = 0; row < BOARD_SIZE; ++row) { 
        std::cout << row + 1 << ' ';  // пользователь видит номера с 1, хотя индексы начинаются с 0
        for (int cell : game.board[row]) {// перебираем значения клеток текущей строки поля
            if (cell == 1) { // управляющие последовательности меняют цвет текста и сбрасывают его после вывода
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

// выполняем игровой цикл до победы, ничьей или выхода пользователя
// принимаем game по ссылке чтобы ходы меняли состояние оригинальной партии
void ConsoleApp::play(Game& game) {
    InputLine line;
    while (true) {
        const bool crosses = game.currentPlayer == 1;
        const char* name = crosses ? game.firstPlayerName : game.secondPlayerName; // получаем указатель на имя текущего игрока без копирования массива
        std::cout << "\nХодит " << name << (crosses ? " (X)\n" : " (O)\n");
        printBoard(game);
        std::cout << "/save — сохранить, /menu — в меню без сохранения, /exit — выход.\n"
                  << "Введите строку и столбец (например 3 5): "; 
        if (!readInput(line) || compareText(line, "/menu") == 0) { // завершаем игровой цикл при выходе из приложения или возврате в меню
            return;
        }
        if (compareText(line, "/save") == 0) { // проверяем команду сохранения до разбора координат
            const char* error = GameStorage::saveGame(game);
            if (error == nullptr) { // функции хранения возвращают nullptr при успехе или указатель на текст ошибки
                std::cout << "Партия сохранена.\n";
            } else {
                std::cout << error << '\n';
            }
            continue; // сохранение не считается ходом, поэтому начинаем цикл заново
        }
        int row = 0;
        int column = 0;
        if (!parseMove(line, row, column)) {
            std::cout << "Введите два целых числа от 1 до 9 через пробел.\n";
            continue; // при неправильном вводе не передаем ход игровому модулю
        }
        // переводим координаты пользователя в индексы массива
        // makeMove изменяет поле, проверяет результат хода и при продолжении игры меняет игрока
        const MoveResult result = GameRules::makeMove(game, row - 1, column - 1);
        if (result == MoveResult::Occupied) {
            std::cout << "Эта клетка уже занята.\n";
        } else if (result == MoveResult::Win) {
            printBoard(game);
            std::cout << "Победа: " << name << "!\n";
            // передаем id партии чтобы одна победа не учитывалась несколько раз
            const char* error = GameStorage::recordWin(game.gameId, name);
            if (error != nullptr) {
                std::cout << "Победа не записана. " << error << '\n';
            }
            return;
        } else if (result == MoveResult::Draw) {
            printBoard(game);
            std::cout << "Ничья. Поле заполнено.\n";
            return;
        } // после обычного хода цикл продолжается с новым игроком
        // при занятой клетке текущий игрок остается прежним
    }
}
// загружаем таблицу побед из модуля хранения и выводим ее в консоль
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
    // перебираем только заполненные записи, не весь выделенный массив
    for (int index = 0; index < scores.count; ++index) {
        std::cout << index + 1 << ". " << scores.entries[index].name << " — " << scores.entries[index].wins << '\n';
    }
}
// запускаем главное меню и вызываем методы в зависимости от выбора пользователя
void ConsoleApp::run() {
    InputLine choice;
    while (!exitRequested) { // флаг позволяет завершить приложение даже при вводе /exit внутри других методов
        std::cout << "\nГОМОКУ\n"
                  << "1 — Имена игроков\n2 — Новая игра\n3 — Загрузить\n"
                  << "4 — Таблица побед\n0 или /exit — Выход\nВыберите пункт: ";
        if (!readInput(choice) || compareText(choice, "0") == 0) {
            return;
        }
        if (compareText(choice, "1") == 0) {
            readNames();
        } else if (compareText(choice, "2") == 0) {  // запрашиваем имена только если они еще не были введены
            // при отмене ввода не создаем новую партию
            if (firstPlayerName[0] == '\0' && !readNames()) {
                continue;
            }
            Game game; // создаем новую партию с начальным состоянием из game.h
    // переносим имена из атрибутов класса в данные конкретной партии
            copyText(game.firstPlayerName, NAME_CAPACITY, firstPlayerName);
            copyText(game.secondPlayerName, NAME_CAPACITY, secondPlayerName);
            // создаем идентификатор для учета победы именно этой партии
            if (!GameStorage::newGameId(game.gameId)) {
                std::cout << "Не удалось создать номер партии.\n";
                continue;
            }
            play(game);
        } else if (compareText(choice, "3") == 0) {
            Game game;
            const char* error = GameStorage::loadGame(game);
            if (error == nullptr) {
                // обновляем имена в консоли чтобы они совпадали с именами загруженной партии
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
