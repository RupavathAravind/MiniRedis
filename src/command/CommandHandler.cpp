#include "command/CommandHandler.h"

#include <string>

RespValue CommandHandler::execute(
    const RespValue& request
) {
    // A Redis command is represented as an array.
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

    // The first element is the command name.
    if (arguments[0].type() != RespType::BulkString) {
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

    // ---------------------------------------------------------
    // PING
    // ---------------------------------------------------------

    if (command == "PING") {
        if (arguments.size() != 1) {
            return RespValue::error(
                "ERR wrong number of arguments for 'ping' command"
            );
        }

        return RespValue::simpleString("PONG");
    }

    // ---------------------------------------------------------
    // Unknown command
    // ---------------------------------------------------------

    return RespValue::error(
        "ERR unknown command '" +
        command +
        "'"
    );
}