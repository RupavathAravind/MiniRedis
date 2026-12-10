#include "persistence/AofManager.h"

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

    if (!file_.is_open()) {
        file_.open(
            filename_,
            std::ios::binary |
            std::ios::app
        );

        if (!file_.is_open()) {
            return false;
        }
    }

    file_.write(
        command.data(),
        static_cast<std::streamsize>(
            command.size()
        )
    );

    file_.flush();

    if (!file_.good()) {
        // Reopen on the next append.
        file_.close();
        file_.clear();
        return false;
    }

    return true;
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
