#include "protocol/RespParser.h"

#include <cassert>
#include <iostream>
#include <string>

void testSimpleString() {
    RespParser parser;

    parser.append(
        "+OK\r\n",
        5
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::SimpleString);
    assert(value.stringValue() == "OK");
}

void testInteger() {
    RespParser parser;

    parser.append(
        ":42\r\n",
        5
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::Integer);
    assert(value.integerValue() == 42);
}

void testBulkString() {
    RespParser parser;

    parser.append(
        "$5\r\nhello\r\n",
        11
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::BulkString);
    assert(value.stringValue() == "hello");
}

void testArray() {
    RespParser parser;

    const std::string request =
        "*2\r\n"
        "$3\r\n"
        "GET\r\n"
        "$4\r\n"
        "name\r\n";

    parser.append(
        request.data(),
        request.size()
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::Array);

    const auto& values =
        value.arrayValue();

    assert(values.size() == 2);

    assert(
        values[0].stringValue() == "GET"
    );

    assert(
        values[1].stringValue() == "name"
    );
}

void testIncompleteMessage() {
    RespParser parser;

    const std::string partial =
        "*2\r\n"
        "$3\r\n"
        "GET\r\n";

    parser.append(
        partial.data(),
        partial.size()
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Incomplete);
}

void testIncrementalParsing() {
    RespParser parser;

    const std::string part1 =
        "*2\r\n"
        "$3\r\n"
        "GE";

    parser.append(
        part1.data(),
        part1.size()
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Incomplete);

    const std::string part2 =
        "T\r\n"
        "$4\r\n"
        "name\r\n";

    parser.append(
        part2.data(),
        part2.size()
    );

    result = parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::Array);

    const auto& values =
        value.arrayValue();

    assert(values.size() == 2);
    assert(values[0].stringValue() == "GET");
    assert(values[1].stringValue() == "name");
}

void testNullBulkString() {
    RespParser parser;

    const std::string data =
        "$-1\r\n";

    parser.append(
        data.data(),
        data.size()
    );

    RespValue value;

    ParseResult result =
        parser.parse(value);

    assert(result == ParseResult::Complete);
    assert(value.type() == RespType::Null);
}

int main() {
    testSimpleString();
    testInteger();
    testBulkString();
    testArray();
    testIncompleteMessage();
    testIncrementalParsing();
    testNullBulkString();

    std::cout
        << "All RESP parser tests passed."
        << std::endl;

    return 0;
}