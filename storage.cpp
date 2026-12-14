#include "storage.h"
#include "files.h"

namespace {

constexpr FilePaths SAVE = {"gomoku_save.txt", "gomoku_save.txt.tmp", "gomoku_save.txt.lock"};
constexpr FilePaths SCORES = {"gomoku_scores.txt", "gomoku_scores.txt.tmp", "gomoku_scores.txt.lock"};
constexpr char SAVE_HEADER[] = "GOMOKU_SAVE_1";
constexpr char SCORES_HEADER[] = "GOMOKU_SCORES_1";
constexpr char LIMIT_ERROR[] = "Журнал заполнен: достигнут предел в 1024 победы.";

// Одна учтённая партия связывает её идентификатор с именем победителя.
struct WinRecord {
    GameId id;
    PlayerName winner;
};

// Заполнены только элементы с индексами от 0 до count - 1.
struct WinLog {
    WinRecord records[MAX_WINS];
    int count = 0;
};

// Проверяет ID партии. В нём должно быть ровно 32 символа из набора 0–9 и a–f.
bool validId(const GameId& id) {
    for (int index = 0; index < ID_LENGTH; ++index) {
        const char digit = id[index];
        if (!(digit >= '0' && digit <= '9') && !(digit >= 'a' && digit <= 'f')) {
            return false;
        }
    }
    return id[ID_LENGTH] == '\0';
}

// Проверяет ID, имена обоих игроков и поле. Возвращает true, если партию можно продолжить.
bool validGame(const Game& game) {
    return validId(game.gameId) && validPlayerName(game.firstPlayerName)
        && validPlayerName(game.secondPlayerName)
        && compareText(game.firstPlayerName, game.secondPlayerName) != 0
        && GameRules::isPlayablePosition(game);
}

// Читает сохранение по строкам и заполняет game. Проверяет, что вся партия прочитана правильно.
bool readPosition(FileReader& file, Game& game) {
    char header[sizeof(SAVE_HEADER)];
    char turn[2];
    if (file.readLine(header, sizeof(header)) != LineResult::Line || compareText(header, SAVE_HEADER) != 0
        || file.readLine(game.gameId, sizeof(game.gameId)) != LineResult::Line
        || file.readLine(game.firstPlayerName, NAME_CAPACITY) != LineResult::Line
        || file.readLine(game.secondPlayerName, NAME_CAPACITY) != LineResult::Line
        || file.readLine(turn, sizeof(turn)) != LineResult::Line || (turn[0] != '1' && turn[0] != '2')) {
        return false;
    }
    game.currentPlayer = turn[0] - '0';
    char cells[BOARD_SIZE + 1];
    for (auto& row : game.board) {
        if (file.readLine(cells, sizeof(cells)) != LineResult::Line) {
            return false;
        }
        for (int column = 0; column < BOARD_SIZE; ++column) {
            if (cells[column] < '0' || cells[column] > '2') {
                return false;
            }
            row[column] = cells[column] - '0';
        }
    }
    return file.readLine(cells, sizeof(cells)) == LineResult::End && validGame(game);
}

// Ищет ID партии в журнале. Возвращает true, если победу в этой партии уже засчитали.
bool alreadyRecorded(const WinLog& log, const GameId& id) {
    for (int index = 0; index < log.count; ++index) {
        if (compareText(log.records[index].id, id) == 0) {
            return true;
        }
    }
    return false;
}

// Читает из файла ID партий и имена победителей и помещает их в log. Если файла ещё нет, журнал считается пустым.
const char* readWins(WinLog& log) {
    FileReader file(SCORES.data);
    if (file.missing()) {
        return nullptr;
    }
    char header[sizeof(SCORES_HEADER)];
    if (file.readLine(header, sizeof(header)) != LineResult::Line || compareText(header, SCORES_HEADER) != 0) {
        return "Не удалось прочитать заголовок таблицы побед.";
    }
    while (true) {
        WinRecord win{};
        const LineResult result = file.readLine(win.id, sizeof(win.id));
        if (result == LineResult::End) {
            return nullptr;
        }
        if (result != LineResult::Line || !validId(win.id)
            || file.readLine(win.winner, NAME_CAPACITY) != LineResult::Line || !validPlayerName(win.winner)
            || alreadyRecorded(log, win.id)) {
            return "Повреждена запись в таблице побед.";
        }
        if (log.count == MAX_WINS) {
            return LIMIT_ERROR;
        }
        log.records[log.count++] = win;
    }
}

// Прибавляет победителю одно очко. Если его имени ещё нет в рейтинге, сначала добавляет для него строку.
void countWin(ScoreTable& scores, const PlayerName& winner) {
    int index = 0;
    while (index < scores.count && compareText(scores.entries[index].name, winner) != 0) {
        ++index;
    }
    if (index == scores.count) {
        copyText(scores.entries[index].name, NAME_CAPACITY, winner);
        scores.entries[index].wins = 0;
        ++scores.count;
    }
    ++scores.entries[index].wins;
}

// Решает, должен ли первый игрок стоять выше второго. Сравнивает число побед, а при равенстве — имена по байтам.
bool higherScore(const ScoreEntry& left, const ScoreEntry& right) {
    if (left.wins == right.wins) {
        return compareText(left.name, right.name) < 0;
    }
    return left.wins > right.wins;
}

// Расставляет игроков по местам. Берёт очередную строку рейтинга и сдвигает соседние, пока не найдёт ей место.
void sortScores(ScoreTable& scores) {
    for (int index = 1; index < scores.count; ++index) {
        const ScoreEntry entry = scores.entries[index];
        int position = index;
        while (position > 0 && higherScore(entry, scores.entries[position - 1])) {
            scores.entries[position] = scores.entries[position - 1];
            --position;
        }
        scores.entries[position] = entry;
    }
}

} // namespace

// Создаёт ID новой партии. Превращает 16 случайных байтов в 32 символа и записывает их в id.
bool GameStorage::newGameId(GameId& id) {
    unsigned char bytes[16];
    if (!randomGameBytes(bytes)) {
        return false;
    }
    constexpr char digits[] = "0123456789abcdef";
    for (int index = 0; index < ID_LENGTH / 2; ++index) {
        id[2 * index] = digits[bytes[index] / 16];
        id[2 * index + 1] = digits[bytes[index] % 16];
    }
    id[ID_LENGTH] = '\0';
    return true;
}

// Проверяет партию и сохраняет её ID, имена, очередь хода и поле, чтобы игру можно было продолжить позже.
const char* GameStorage::saveGame(const Game& game) {
    if (!validGame(game)) {
        return "Можно сохранить только корректную незавершённую партию.";
    }
    WriteLock lock(SAVE.lock);
    if (!lock.acquired()) {
        return "Не удалось начать запись сохранения. Проверьте права на папку и блокировку.";
    }
    FileWriter file(SAVE);
    file.writeLine(SAVE_HEADER);
    file.writeLine(game.gameId);
    file.writeLine(game.firstPlayerName);
    file.writeLine(game.secondPlayerName);
    file.writeLine(game.currentPlayer == 1 ? "1" : "2");
    for (const auto& row : game.board) {
        char cells[BOARD_SIZE + 1]{};
        for (int column = 0; column < BOARD_SIZE; ++column) {
            cells[column] = static_cast<char>('0' + row[column]);
        }
        file.writeLine(cells);
    }
    return file.commit() ? nullptr : "Не удалось записать файл сохранения.";
}

// Загружает сохранение во временную партию loaded. Копирует её в game только после успешной проверки.
const char* GameStorage::loadGame(Game& game) {
    FileReader file(SAVE.data);
    if (file.missing()) {
        return "Сохранённая партия не найдена.";
    }
    Game loaded;
    if (!readPosition(file, loaded)) {
        return "Не удалось прочитать сохранение: проверьте доступ, данные и состояние партии.";
    }
    game = loaded;
    return nullptr;
}

// Записывает ID партии и имя победителя в журнал. Если такой ID уже есть, повторную победу пропускает.
const char* GameStorage::recordWin(const GameId& id, const char* winner) {
    if (!validId(id) || !validPlayerName(winner)) {
        return "Некорректные данные победителя.";
    }
    // Блокировку держим от чтения старого журнала до замены новой версией.
    WriteLock lock(SCORES.lock);
    if (!lock.acquired()) {
        return "Не удалось начать запись рейтинга. Проверьте права на папку и блокировку.";
    }
    WinLog log;
    const char* error = readWins(log);
    if (error != nullptr) {
        return error;
    }
    if (alreadyRecorded(log, id)) {
        return nullptr;
    }
    if (log.count == MAX_WINS) {
        return LIMIT_ERROR;
    }
    FileWriter file(SCORES);
    file.writeLine(SCORES_HEADER);
    for (int index = 0; index < log.count; ++index) {
        file.writeLine(log.records[index].id);
        file.writeLine(log.records[index].winner);
    }
    file.writeLine(id);
    file.writeLine(winner);
    return file.commit() ? nullptr : "Не удалось записать таблицу побед.";
}

// Читает журнал побед, считает очки каждого игрока и заполняет scores готовым рейтингом.
const char* GameStorage::loadScores(ScoreTable& scores) {
    WinLog log;
    const char* error = readWins(log);
    if (error != nullptr) {
        return error;
    }
    // Строк рейтинга не больше, чем проверенных записей журнала (MAX_WINS).
    scores.count = 0;
    for (int index = 0; index < log.count; ++index) {
        countWin(scores, log.records[index].winner);
    }
    sortScores(scores);
    return nullptr;
}
