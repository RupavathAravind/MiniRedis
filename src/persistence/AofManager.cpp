#include "persistence/AofManager.h"

#include <fstream>
#include <sstream>


AofManager::AofManager(
    const std::string& filename
)
    : filename_(filename) {
}


// ============================================================
// APPEND
// ============================================================

bool AofManager::append(
    const std::string& command
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    std::ofstream file(
        filename_,
        std::ios::binary |
        std::ios::app
    );

    if (!file.is_open()) {
        return false;
    }

    file.write(
        command.data(),
        static_cast<std::streamsize>(
            command.size()
        )
    );

    file.flush();

    return file.good();
}


// ============================================================
// LOAD
// ============================================================

bool AofManager::load(
    std::string& contents
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    std::ifstream file(
        filename_,
        std::ios::binary
    );

    if (!file.is_open()) {
        contents.clear();

        return true;
    }

    std::ostringstream stream;

    stream << file.rdbuf();

    contents =
        stream.str();

    return file.good() ||
           file.eof();
}