#pragma once

#include "protocol/RespValue.h"
#include "storage/KeyValueStore.h"
#include "persistence/AofManager.h"

class CommandHandler {
public:
    explicit CommandHandler(
        KeyValueStore& store,
        AofManager* aof = nullptr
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

    RespValue handleExpire(
        const std::vector<RespValue>& arguments
    );

    RespValue handleTtl(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHSet(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHGet(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHDel(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHExists(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHGetAll(
        const std::vector<RespValue>& arguments
    );

    RespValue handleHLen(
        const std::vector<RespValue>& arguments
    );

    RespValue handleLPush(
        const std::vector<RespValue>& arguments
    );

    RespValue handleRPush(
        const std::vector<RespValue>& arguments
    );

    RespValue handleLPop(
        const std::vector<RespValue>& arguments
    );

    RespValue handleRPop(
        const std::vector<RespValue>& arguments
    );

    RespValue handleLRange(
        const std::vector<RespValue>& arguments
    );

    RespValue handleLLen(
        const std::vector<RespValue>& arguments
    );

        // ========================================================
    // Set operations
    // ========================================================

    RespValue handleSAdd(
        const std::vector<RespValue>& arguments
    );

    RespValue handleSRem(
        const std::vector<RespValue>& arguments
    );

    RespValue handleSIsMember(
        const std::vector<RespValue>& arguments
    );

    RespValue handleSMembers(
        const std::vector<RespValue>& arguments
    );

    RespValue handleSCard(
        const std::vector<RespValue>& arguments
    );

    KeyValueStore& store_;

    AofManager* aof_;

    
};