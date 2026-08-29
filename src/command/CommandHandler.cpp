#include "command/CommandHandler.h"

#include <string>
#include <vector>

CommandHandler::CommandHandler(
    KeyValueStore& store
)
    : store_(store) {
}

RespValue CommandHandler::execute(
    const RespValue& request
) {
    if (request.type() != RespType::Array) {
        return RespValue::error(
            "ERR expected array"
        );
    }

    const auto& arguments =
        request.arrayValue();

    if (arguments.empty()) {
        return RespValue::error(
            "ERR empty command"
        );
    }

    if (arguments[0].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR command must be a bulk string"
        );
    }

    std::string command =
        arguments[0].stringValue();

    // Redis commands are case-insensitive.
    for (char& character : command) {
        if (character >= 'a' &&
            character <= 'z') {

            character =
                static_cast<char>(
                    character - 'a' + 'A'
                );
        }
    }

    if (command == "PING") {
        return handlePing(arguments);
    }

    if (command == "SET") {
        return handleSet(arguments);
    }

    if (command == "GET") {
        return handleGet(arguments);
    }

    if (command == "DEL") {
        return handleDel(arguments);
    }

    if (command == "EXISTS") {
        return handleExists(arguments);
    }

    if (command == "INCR") {
        return handleIncr(arguments);
    }

    if (command == "DECR") {
        return handleDecr(arguments);
    }

    return RespValue::error(
        "ERR unknown command '" +
        command +
        "'"
    );
}


// ============================================================
// PING
// ============================================================

RespValue CommandHandler::handlePing(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 1) {
        return RespValue::error(
            "ERR wrong number of arguments for 'ping' command"
        );
    }

    return RespValue::simpleString("PONG");
}


// ============================================================
// SET
// ============================================================

RespValue CommandHandler::handleSet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'set' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    if (arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR value must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& value =
        arguments[2].stringValue();

    store_.set(key, value);

    return RespValue::simpleString("OK");
}


// ============================================================
// GET
// ============================================================

RespValue CommandHandler::handleGet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'get' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::string value;

    bool found =
        store_.get(key, value);

    if (!found) {
        return RespValue::null();
    }

    return RespValue::bulkString(value);
}


// ============================================================
// DEL
// ============================================================

RespValue CommandHandler::handleDel(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'del' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    bool deleted =
        store_.del(key);

    return RespValue::integer(
        deleted ? 1 : 0
    );
}


// ============================================================
// EXISTS
// ============================================================

RespValue CommandHandler::handleExists(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'exists' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    bool exists =
        store_.exists(key);

    return RespValue::integer(
        exists ? 1 : 0
    );
}

// ============================================================
// INCR
// ============================================================

RespValue CommandHandler::handleIncr(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'incr' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    long long result = 0;

    bool success =
        store_.increment(
            key,
            result
        );

    if (!success) {
        return RespValue::error(
            "ERR value is not an integer"
        );
    }

    return RespValue::integer(result);
}

// ============================================================
// DECR
// ============================================================

RespValue CommandHandler::handleDecr(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'decr' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    long long result = 0;

    bool success =
        store_.decrement(
            key,
            result
        );

    if (!success) {
        return RespValue::error(
            "ERR value is not an integer"
        );
    }

    return RespValue::integer(result);
}