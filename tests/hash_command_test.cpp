#include "command/CommandHandler.h"
#include "protocol/RespParser.h"
#include "protocol/RespSerializer.h"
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

    assert(result == ParseResult::Complete);

    return handler.execute(request);
}

std::string serialize(
    const RespValue& value
) {
    return RespSerializer::serialize(value);
}

int main() {

    KeyValueStore store;
    CommandHandler handler(store);

    // ========================================================
    // HSET
    // ========================================================

    RespValue hset =
        executeCommand(
            handler,
            "*4\r\n"
            "$4\r\n"
            "HSET\r\n"
            "$4\r\n"
            "user\r\n"
            "$4\r\n"
            "name\r\n"
            "$5\r\n"
            "Alice\r\n"
        );

    assert(
        serialize(hset) == ":1\r\n"
    );

    // ========================================================
    // HGET
    // ========================================================

    RespValue hget =
        executeCommand(
            handler,
            "*3\r\n"
            "$4\r\n"
            "HGET\r\n"
            "$4\r\n"
            "user\r\n"
            "$4\r\n"
            "name\r\n"
        );

    assert(
        serialize(hget) ==
        "$5\r\n"
        "Alice\r\n"
    );

    // ========================================================
    // HGET missing field
    // ========================================================

    RespValue missing =
        executeCommand(
            handler,
            "*3\r\n"
            "$4\r\n"
            "HGET\r\n"
            "$4\r\n"
            "user\r\n"
            "$5\r\n"
            "email\r\n"
        );

    assert(
        serialize(missing) ==
        "$-1\r\n"
    );

    // ========================================================
    // HEXISTS
    // ========================================================

    RespValue hexists =
        executeCommand(
            handler,
            "*3\r\n"
            "$7\r\n"
            "HEXISTS\r\n"
            "$4\r\n"
            "user\r\n"
            "$4\r\n"
            "name\r\n"
        );

    assert(
        serialize(hexists) ==
        ":1\r\n"
    );

    // ========================================================
    // HLEN
    // ========================================================

    RespValue hlen =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "HLEN\r\n"
            "$4\r\n"
            "user\r\n"
        );

    assert(
        serialize(hlen) ==
        ":1\r\n"
    );

    // ========================================================
    // Add second field
    // ========================================================

    RespValue second =
        executeCommand(
            handler,
            "*4\r\n"
            "$4\r\n"
            "HSET\r\n"
            "$4\r\n"
            "user\r\n"
            "$3\r\n"
            "age\r\n"
            "$2\r\n"
            "21\r\n"
        );

    assert(
        serialize(second) ==
        ":1\r\n"
    );

    // ========================================================
    // HLEN should now be 2
    // ========================================================

    RespValue hlen2 =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "HLEN\r\n"
            "$4\r\n"
            "user\r\n"
        );

    assert(
        serialize(hlen2) ==
        ":2\r\n"
    );

    // ========================================================
    // HGET age
    // ========================================================

    RespValue age =
        executeCommand(
            handler,
            "*3\r\n"
            "$4\r\n"
            "HGET\r\n"
            "$4\r\n"
            "user\r\n"
            "$3\r\n"
            "age\r\n"
        );

    assert(
        serialize(age) ==
        "$2\r\n"
        "21\r\n"
    );

    // ========================================================
    // HDEL
    // ========================================================

    RespValue hdel =
        executeCommand(
            handler,
            "*3\r\n"
            "$4\r\n"
            "HDEL\r\n"
            "$4\r\n"
            "user\r\n"
            "$3\r\n"
            "age\r\n"
        );

    assert(
        serialize(hdel) ==
        ":1\r\n"
    );

    // ========================================================
    // HDEL again -> field doesn't exist
    // ========================================================

    RespValue hdelMissing =
        executeCommand(
            handler,
            "*3\r\n"
            "$4\r\n"
            "HDEL\r\n"
            "$4\r\n"
            "user\r\n"
            "$3\r\n"
            "age\r\n"
        );

    assert(
        serialize(hdelMissing) ==
        ":0\r\n"
    );

    // ========================================================
    // HEXISTS after deletion
    // ========================================================

    RespValue hexistsAfterDelete =
        executeCommand(
            handler,
            "*3\r\n"
            "$7\r\n"
            "HEXISTS\r\n"
            "$4\r\n"
            "user\r\n"
            "$3\r\n"
            "age\r\n"
        );

    assert(
        serialize(hexistsAfterDelete) ==
        ":0\r\n"
    );

    // ========================================================
    // HGETALL
    // ========================================================

    RespValue hgetall =
        executeCommand(
            handler,
            "*2\r\n"
            "$7\r\n"
            "HGETALL\r\n"
            "$4\r\n"
            "user\r\n"
        );

    assert(
        hgetall.type() == RespType::Array
    );

    const auto& values =
        hgetall.arrayValue();

    assert(values.size() == 2);

    assert(
        values[0].type() ==
        RespType::BulkString
    );

    assert(
        values[1].type() ==
        RespType::BulkString
    );

    assert(
        values[0].stringValue() ==
        "name"
    );

    assert(
        values[1].stringValue() ==
        "Alice"
    );

    // ========================================================
    // Missing hash
    // ========================================================

    RespValue missingHash =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "HLEN\r\n"
            "$7\r\n"
            "missing\r\n"
        );

    assert(
        serialize(missingHash) ==
        ":0\r\n"
    );

    std::cout
        << "All hash command tests passed."
        << std::endl;

    return 0;
}