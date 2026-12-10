#pragma once

#include <fstream>
#include <mutex>
#include <string>

// Append-only file used for persistence.
//
// The file is opened once on the first append and kept open, so a write
// command costs one write + flush instead of an open/close per command.
class AofManager {
public:
    explicit AofManager(
        const std::string& filename
    );

    bool append(
        const std::string& command
    );

    bool load(
        std::string& contents
    );

private:
    std::string filename_;

    std::ofstream file_;

    std::mutex mutex_;
};
