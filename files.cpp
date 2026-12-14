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
