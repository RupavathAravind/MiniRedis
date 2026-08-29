#pragma once

#include "protocol/RespValue.h"
#include "storage/KeyValueStore.h"

class CommandHandler {
public:
    explicit CommandHandler(
        KeyValueStore& store
    );

    RespValue execute(
        const RespValue& request
    );

private:
    RespValue handlePing(
        const std::vector<RespValue>& arguments
    );

    RespValue handleSet(
        const std::vector<RespValue>& arguments
    );

    RespValue handleGet(
        const std::vector<RespValue>& arguments
    );

    RespValue handleDel(
        const std::vector<RespValue>& arguments
    );

    RespValue handleExists(
        const std::vector<RespValue>& arguments
    );

    RespValue handleIncr(
        const std::vector<RespValue>& arguments
    );

    RespValue handleDecr(
        const std::vector<RespValue>& arguments
    );

    KeyValueStore& store_;
};

    