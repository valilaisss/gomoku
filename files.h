#ifndef GOMOKU_FILES_H
#define GOMOKU_FILES_H

struct FilePaths {
    const char* data;
    const char* temporary;
    const char* lock;
};

enum class LineResult { Line, End, Error };

class FileReader {
public:
    explicit FileReader(const char* path);
    ~FileReader();
    FileReader(const FileReader&) = delete;
    FileReader& operator=(const FileReader&) = delete;
    bool missing() const { return absent; }
    LineResult readLine(char* line, int capacity);

private:
    int descriptor;
    bool absent;
    char buffer[4096];
    int position = 0;
    int available = 0;
    int nextByte();
};

class WriteLock {
public:
    explicit WriteLock(const char* directory);
    ~WriteLock();
    WriteLock(const WriteLock&) = delete;
    WriteLock& operator=(const WriteLock&) = delete;
    bool acquired() const { return path != nullptr; }
private:
    const char* path;
};

class FileWriter {
public:
    explicit FileWriter(const FilePaths& paths);
    ~FileWriter();
    FileWriter(const FileWriter&) = delete;
    FileWriter& operator=(const FileWriter&) = delete;
    void writeLine(const char* line);
    bool commit();
private:
    const FilePaths& paths;
    int descriptor;
    bool failed;
    bool ownsTemporary;
};

bool randomGameBytes(unsigned char (&bytes)[16]);

#endif
