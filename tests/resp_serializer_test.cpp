#include "protocol/RespSerializer.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

void testSimpleString() {
    RespValue value = RespValue::simpleString("OK");

    std::string result =
        RespSerializer::serialize(value);

    assert(result == "+OK\r\n");
}

void testError() {
    RespValue value =
        RespValue::error("ERR something went wrong");

    std::string result =
        RespSerializer::serialize(value);

    assert(result == "-ERR something went wrong\r\n");
}

void testInteger() {
    RespValue value =
        RespValue::integer(42);

    std::string result =
        RespSerializer::serialize(value);

    assert(result == ":42\r\n");
}

void testBulkString() {
    RespValue value =
        RespValue::bulkString("hello");

    std::string result =
        RespSerializer::serialize(value);

    assert(result == "$5\r\nhello\r\n");
}

void testArray() {
    RespValue value = RespValue::array({
        RespValue::bulkString("GET"),
        RespValue::bulkString("name")
    });

    std::string result =
        RespSerializer::serialize(value);

    assert(
        result ==
        "*2\r\n"
        "$3\r\n"
        "GET\r\n"
        "$4\r\n"
        "name\r\n"
    );
}

void testNull() {
    RespValue value =
        RespValue::null();

    std::string result =
        RespSerializer::serialize(value);

    assert(result == "$-1\r\n");
}

int main() {
    testSimpleString();
    testError();
    testInteger();
    testBulkString();
    testArray();
    testNull();

    std::cout << "All RESP serializer tests passed."
              << std::endl;

    return 0;
}