// защищает заголовочный файл от повторного подключения
#pragma once

// хранит пути к основному файлу, временному файлу и блокировке
struct FilePaths {
    const char* data;
    const char* temporary;
    const char* lock;
};

// возможные результаты чтения: строка прочитана, конец файла или ошибка
enum class LineResult { Line, End, Error };

// класс для построчного чтения данных из файла
class FileReader {
public:
    // открывает файл по указанному пути
    explicit FileReader(const char* path);
    // закрывает файл при уничтожении объекта
    ~FileReader();
    // запрещаем копирование объекта, чтобы избежать повторного закрытия файла
    FileReader(const FileReader&) = delete;
    FileReader& operator=(const FileReader&) = delete;
    // проверяет, отсутствует ли файл
    bool missing() const { return absent; }
    // считывает строку с учётом вместимости массива
    LineResult readLine(char* line, int capacity);

private:
    // файловый дескриптор для доступа к открытому файлу
    int descriptor;
    bool absent;
    // буфер для хранения считанных данных
    char buffer[4096];
    // текущая позиция чтения в буфере
    int position = 0;
    // количество байтов, считанных в буфер
    int available = 0;
    // возвращает следующий байт из файла
    int nextByte();
};

// класс для защиты файлов от одновременной записи
class WriteLock {
public:
    // пытается получить блокировку путём создания директории
    explicit WriteLock(const char* directory);
    // освобождает блокировку при уничтожении объекта
    ~WriteLock();
    // запрещаем копирование объекта, чтобы избежать повторного снятия блокировки
    WriteLock(const WriteLock&) = delete;
    WriteLock& operator=(const WriteLock&) = delete;
    // проверяет, удалось ли получить блокировку
    bool acquired() const { return path != nullptr; }
private:
    // путь к директории блокировки
    const char* path;
};

// класс для безопасной записи данных через временный файл
class FileWriter {
public:
    // подготавливает временный файл для записи
    explicit FileWriter(const FilePaths& paths);
    // освобождает ресурсы и при необходимости удаляет временный файл
    ~FileWriter();
    // запрещаем копирование объекта, чтобы избежать конфликтов при записи
    FileWriter(const FileWriter&) = delete;
    FileWriter& operator=(const FileWriter&) = delete;
    // записывает строку во временный файл
    void writeLine(const char* line);
    // завершает запись и заменяет основной файл временным
    bool commit();
private:
    // ссылка на структуру с путями к файлам
    const FilePaths& paths;
    // файловый дескриптор временного файла
    int descriptor;
    // показывает, произошла ли ошибка при записи
    bool failed;
    // показывает, принадлежит ли временный файл текущему объекту
    bool ownsTemporary;
};

// заполняет массив из 16 случайных байтов для создания идентификатора партии
bool randomGameBytes(unsigned char (&bytes)[16]);
