#include "command/CommandHandler.h"

#include <cassert>
#include <iostream>

void testIncrementMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("INCR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == 1);
}


void testIncrementExistingValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "10"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("INCR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == 11);
}


void testDecrementExistingValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "10"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DECR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == 9);
}


void testDecrementMissingKey() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DECR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == -1);
}


void testIncrementNegativeValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "-5"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("INCR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == -4);
}


void testDecrementNegativeValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "-5"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DECR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Integer);
    assert(response.integerValue() == -6);
}


void testIncrementInvalidValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "hello"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("INCR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Error);
    assert(
        response.stringValue() ==
        "ERR value is not an integer"
    );
}


void testDecrementInvalidValue() {
    KeyValueStore store;

    store.set(
        "counter",
        "hello"
    );

    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DECR"),
            RespValue::bulkString("counter")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Error);
    assert(
        response.stringValue() ==
        "ERR value is not an integer"
    );
}


void testIncrementWrongArguments() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("INCR")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Error);
}


void testDecrementWrongArguments() {
    KeyValueStore store;
    CommandHandler handler(store);

    RespValue request =
        RespValue::array({
            RespValue::bulkString("DECR"),
            RespValue::bulkString("a"),
            RespValue::bulkString("b")
        });

    RespValue response =
        handler.execute(request);

    assert(response.type() == RespType::Error);
}


int main() {

    testIncrementMissingKey();
    testIncrementExistingValue();

    testDecrementExistingValue();
    testDecrementMissingKey();

    testIncrementNegativeValue();
    testDecrementNegativeValue();

    testIncrementInvalidValue();
    testDecrementInvalidValue();

    testIncrementWrongArguments();
    testDecrementWrongArguments();

    std::cout
        << "All INCR/DECR command tests passed."
        << std::endl;

    return 0;
}