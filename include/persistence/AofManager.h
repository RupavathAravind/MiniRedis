#pragma once

#include <fstream>
#include <mutex>
#include <string>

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

    std::mutex mutex_;
};