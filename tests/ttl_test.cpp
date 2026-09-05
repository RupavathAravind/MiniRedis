#include "command/CommandHandler.h"
#include "protocol/RespParser.h"
#include "protocol/RespSerializer.h"
#include "storage/KeyValueStore.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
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


// ============================================================
// EXPIRE existing key
// ============================================================

void testExpireExistingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue setResult =
        executeCommand(
            handler,
            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$3\r\n"
            "foo\r\n"
            "$3\r\n"
            "bar\r\n"
        );

    assert(
        setResult.type() ==
        RespType::SimpleString
    );

    RespValue expireResult =
        executeCommand(
            handler,
            "*3\r\n"
            "$6\r\n"
            "EXPIRE\r\n"
            "$3\r\n"
            "foo\r\n"
            "$2\r\n"
            "10\r\n"
        );

    assert(
        expireResult.type() ==
        RespType::Integer
    );

    assert(
        expireResult.integerValue() == 1
    );
}


// ============================================================
// EXPIRE missing key
// ============================================================

void testExpireMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue result =
        executeCommand(
            handler,
            "*3\r\n"
            "$6\r\n"
            "EXPIRE\r\n"
            "$7\r\n"
            "missing\r\n"
            "$2\r\n"
            "10\r\n"
        );

    assert(
        result.type() ==
        RespType::Integer
    );

    assert(
        result.integerValue() == 0
    );
}


// ============================================================
// TTL persistent key
// ============================================================

void testTtlPersistentKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
    );

    RespValue result =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        result.type() ==
        RespType::Integer
    );

    assert(
        result.integerValue() == -1
    );
}


// ============================================================
// TTL after EXPIRE
// ============================================================

void testTtlAfterExpire() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
    );

    executeCommand(
        handler,
        "*3\r\n"
        "$6\r\n"
        "EXPIRE\r\n"
        "$3\r\n"
        "foo\r\n"
        "$1\r\n"
        "2\r\n"
    );

    RespValue result =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        result.type() ==
        RespType::Integer
    );

    assert(
        result.integerValue() >= 0 &&
        result.integerValue() <= 2
    );
}


// ============================================================
// Expired key disappears
// ============================================================

void testKeyExpires() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
    );

    executeCommand(
        handler,
        "*3\r\n"
        "$6\r\n"
        "EXPIRE\r\n"
        "$3\r\n"
        "foo\r\n"
        "$1\r\n"
        "1\r\n"
    );

    std::this_thread::sleep_for(
        std::chrono::milliseconds(1200)
    );

    RespValue getResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        getResult.type() ==
        RespType::Null
    );

    RespValue ttlResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        ttlResult.type() ==
        RespType::Integer
    );

    assert(
        ttlResult.integerValue() == -2
    );
}


// ============================================================
// EXPIRE 0 deletes immediately
// ============================================================

void testExpireZero() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
    );

    RespValue expireResult =
        executeCommand(
            handler,
            "*3\r\n"
            "$6\r\n"
            "EXPIRE\r\n"
            "$3\r\n"
            "foo\r\n"
            "$1\r\n"
            "0\r\n"
        );

    assert(
        expireResult.type() ==
        RespType::Integer
    );

    assert(
        expireResult.integerValue() == 1
    );

    RespValue ttlResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        ttlResult.integerValue() == -2
    );
}


// ============================================================
// INCR removes expiration
// ============================================================

void testIncrClearsExpiration() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$7\r\n"
        "counter\r\n"
        "$1\r\n"
        "5\r\n"
    );

    executeCommand(
        handler,
        "*3\r\n"
        "$6\r\n"
        "EXPIRE\r\n"
        "$7\r\n"
        "counter\r\n"
        "$2\r\n"
        "10\r\n"
    );

    RespValue incrResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$4\r\n"
            "INCR\r\n"
            "$7\r\n"
            "counter\r\n"
        );

    assert(
        incrResult.type() ==
        RespType::Integer
    );

    assert(
        incrResult.integerValue() == 6
    );

    RespValue ttlResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$7\r\n"
            "counter\r\n"
        );

    assert(
        ttlResult.integerValue() == -1
    );
}


// ============================================================
// SET clears previous expiration
// ============================================================

void testSetClearsExpiration() {
    KeyValueStore store;
    CommandHandler handler(store);

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
    );

    executeCommand(
        handler,
        "*3\r\n"
        "$6\r\n"
        "EXPIRE\r\n"
        "$3\r\n"
        "foo\r\n"
        "$2\r\n"
        "10\r\n"
    );

    executeCommand(
        handler,
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "new\r\n"
    );

    RespValue ttlResult =
        executeCommand(
            handler,
            "*2\r\n"
            "$3\r\n"
            "TTL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(
        ttlResult.integerValue() == -1
    );
}


// ============================================================
// Main
// ============================================================

int main() {
    testExpireExistingKey();
    testExpireMissingKey();
    testTtlPersistentKey();
    testTtlAfterExpire();
    testKeyExpires();
    testExpireZero();
    testIncrClearsExpiration();
    testSetClearsExpiration();

    std::cout
        << "All TTL/expiration tests passed."
        << std::endl;

    return 0;
}