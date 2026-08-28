#include "command/CommandHandler.h"

#include <cassert>
#include <iostream>
#include <string>

void testPing() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("PING")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::SimpleString);

    assert(response.stringValue() ==
           "PONG");
}

void testSet() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("SET"),
            RespValue::bulkString("name"),
            RespValue::bulkString("Prashanth")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::SimpleString);

    assert(response.stringValue() ==
           "OK");

    std::string value;

    assert(store.get("name", value));
    assert(value == "Prashanth");
}

void testGet() {
    KeyValueStore store;

    store.set("name", "Prashanth");

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("GET"),
            RespValue::bulkString("name")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::BulkString);

    assert(response.stringValue() ==
           "Prashanth");
}

void testGetMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("GET"),
            RespValue::bulkString("missing")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Null);
}

void testDelete() {
    KeyValueStore store;

    store.set("name", "Prashanth");

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DEL"),
            RespValue::bulkString("name")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Integer);

    assert(response.integerValue() == 1);

    assert(!store.exists("name"));
}

void testDeleteMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DEL"),
            RespValue::bulkString("missing")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Integer);

    assert(response.integerValue() == 0);
}

void testExists() {
    KeyValueStore store;

    store.set("name", "Prashanth");

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("EXISTS"),
            RespValue::bulkString("name")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Integer);

    assert(response.integerValue() == 1);
}

void testExistsMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("EXISTS"),
            RespValue::bulkString("missing")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Integer);

    assert(response.integerValue() == 0);
}

void testCaseInsensitiveCommands() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("ping")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::SimpleString);

    assert(response.stringValue() ==
           "PONG");
}

void testUnknownCommand() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("UNKNOWN")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Error);
}

void testWrongArgumentCount() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("GET")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Error);
}

void testInvalidRequest() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::bulkString("PING");

    RespValue response =
        handler.execute(request);

    assert(response.type() ==
           RespType::Error);
}

int main() {
    testPing();

    testSet();

    testGet();

    testGetMissingKey();

    testDelete();

    testDeleteMissingKey();

    testExists();

    testExistsMissingKey();

    testCaseInsensitiveCommands();

    testUnknownCommand();

    testWrongArgumentCount();

    testInvalidRequest();

    std::cout
        << "All command handler tests passed."
        << std::endl;

    return 0;
}