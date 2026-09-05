#include "command/CommandHandler.h"
#include "protocol/RespParser.h"
#include "storage/KeyValueStore.h"

#include <cassert>
#include <iostream>
#include <string>

RespValue executeCommand(
    CommandHandler& handler,
    const std::string& command
) {
    RespParser parser;

    parser.append(
        command.data(),
        command.size()
    );

    RespValue request;

    ParseResult result =
        parser.parse(request);

    assert(
        result != ParseResult::Incomplete
    );

    assert(
        result != ParseResult::Error
    );

    return handler.execute(request);
}

int main() {
    KeyValueStore store;
    CommandHandler handler(store);

    // ========================================================
    // RPUSH
    // ========================================================

    RespValue response =
        executeCommand(
            handler,
            "*3\r\n"
            "$5\r\n"
            "RPUSH\r\n"
            "$4\r\n"
            "list\r\n"
            "$5\r\n"
            "hello\r\n"
        );

    assert(
        response.type() ==
        RespType::Integer
    );

    assert(
        response.integerValue() == 1
    );

    // ========================================================
    // RPUSH second element
    // ========================================================

    response =
        executeCommand(
            handler,
            "*3\r\n"
            "$5\r\n"
            "RPUSH\r\n"
            "$4\r\n"
            "list\r\n"
            "$5\r\n"
            "world\r\n"
        );

    assert(
        response.integerValue() == 2
    );

    // ========================================================
    // LPUSH
    // ========================================================

    response =
        executeCommand(
            handler,
            "*3\r\n"
            "$5\r\n"
            "LPUSH\r\n"
            "$4\r\n"
            "list\r\n"
            "$5\r\n"
            "first\r\n"
        );

    assert(
        response.integerValue() == 3
    );

    // ========================================================
    // LLEN
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "LLEN\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.type() ==
        RespType::Integer
    );

    assert(
        response.integerValue() == 3
    );

    // ========================================================
    // LRANGE
    // Expected:
    // first
    // hello
    // world
    // ========================================================

    response =
        executeCommand(
            handler,
            "*4\r\n"
            "$6\r\n"
            "LRANGE\r\n"
            "$4\r\n"
            "list\r\n"
            "$1\r\n"
            "0\r\n"
            "$2\r\n"
            "-1\r\n"
        );

    assert(
        response.type() ==
        RespType::Array
    );

    const auto& values =
        response.arrayValue();

    assert(
        values.size() == 3
    );

    assert(
        values[0].stringValue() ==
        "first"
    );

    assert(
        values[1].stringValue() ==
        "hello"
    );

    assert(
        values[2].stringValue() ==
        "world"
    );

    // ========================================================
    // LPOP
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "LPOP\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.type() ==
        RespType::BulkString
    );

    assert(
        response.stringValue() ==
        "first"
    );

    // ========================================================
    // RPOP
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "RPOP\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.type() ==
        RespType::BulkString
    );

    assert(
        response.stringValue() ==
        "world"
    );

    // ========================================================
    // LLEN after pops
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "LLEN\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.integerValue() == 1
    );

    // ========================================================
    // LPOP final element
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "LPOP\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.type() ==
        RespType::BulkString
    );

    assert(
        response.stringValue() ==
        "hello"
    );

    // ========================================================
    // LPOP empty list
    // ========================================================

    response =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "LPOP\r\n"
            "$4\r\n"
            "list\r\n"
        );

    assert(
        response.type() ==
        RespType::Null
    );

    std::cout
        << "All list command tests passed."
        << std::endl;

    return 0;
}