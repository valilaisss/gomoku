#include "files.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#include <bcrypt.h>
#else
#include <stdio.h>
#include <sys/random.h>
#endif

namespace {

#ifdef _WIN32
constexpr int BINARY_MODE = O_BINARY;
#else
constexpr int BINARY_MODE = 0;
#endif

bool writeBytes(int descriptor, const char* data, int length) {
    int written = 0;
    while (written < length) {
        const auto count = write(descriptor, data + written, static_cast<unsigned>(length - written));
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            return false;
        }
        written += static_cast<int>(count);
    }
    return true;
}

}

FileReader::FileReader(const char* path)
    : descriptor(open(path, O_RDONLY | BINARY_MODE)), absent(descriptor < 0 && errno == ENOENT) {}

FileReader::~FileReader() {
    if (descriptor >= 0) {
        close(descriptor);
    }
}

int FileReader::nextByte() {
    if (descriptor < 0 || available < 0) {
        return -2;
    }
    if (position == available) {
        do {
            available = static_cast<int>(read(descriptor, buffer, sizeof(buffer)));
        } while (available < 0 && errno == EINTR);
        position = 0;
        if (available <= 0) {
            return available == 0 ? -1 : -2;
        }
    }
    return static_cast<unsigned char>(buffer[position++]);
}

LineResult FileReader::readLine(char* line, int capacity) {
    int length = 0;
    while (true) {
        int symbol = nextByte();
        if (symbol == '\r') {
            symbol = nextByte();
            if (symbol != '\n' && symbol != -1) {
                return LineResult::Error;
            }
            symbol = '\n';
        }
        if (symbol == '\n' || symbol == -1) {
            line[length] = '\0';
            return (symbol == -1 && length == 0) ? LineResult::End : LineResult::Line;
        }
        if (symbol < 1 || length >= capacity - 1) {
            return LineResult::Error;
        }
        line[length++] = static_cast<char>(symbol);
    }
}
WriteLock::WriteLock(const char* directory) : path(nullptr) {
#ifdef _WIN32
    const int result = _mkdir(directory);
#else
    const int result = mkdir(directory, 0700);
#endif
    if (result == 0) {
        path = directory;
    }
}

WriteLock::~WriteLock() {
    if (path != nullptr) {
        rmdir(path);
    }
}

FileWriter::FileWriter(const FilePaths& target)
    : paths(target),
      descriptor(open(target.temporary, O_WRONLY | O_CREAT | O_TRUNC | BINARY_MODE, 0600)),
      failed(descriptor < 0), ownsTemporary(descriptor >= 0) {}

FileWriter::~FileWriter() {
    if (descriptor >= 0) {
        close(descriptor);
    }
    if (ownsTemporary) {
        unlink(paths.temporary);
    }
}

void FileWriter::writeLine(const char* line) {
    if (failed) {
        return;
    }
    int length = 0;
    while (line[length] != '\0') {
        ++length;
    }
    failed = !writeBytes(descriptor, line, length) || !writeBytes(descriptor, "\n", 1);
}

bool FileWriter::commit() {
    if (descriptor < 0) {
        return false;
    }
    const int closeResult = close(descriptor);
    descriptor = -1;
    if (failed || closeResult != 0) {
        return false;
    }
#ifdef _WIN32
    const bool replaced = MoveFileExA(paths.temporary, paths.data, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    const bool replaced = renameat(AT_FDCWD, paths.temporary, AT_FDCWD, paths.data) == 0;
#endif
    ownsTemporary = !replaced;
    return replaced;
}

bool randomGameBytes(unsigned char (&bytes)[16]) {
#ifdef _WIN32
    return BCryptGenRandom(nullptr, bytes, sizeof(bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
    return getentropy(bytes, sizeof(bytes)) == 0;
#endif
}
