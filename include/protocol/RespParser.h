#pragma once

#include "protocol/RespValue.h"

#include <cstddef>
#include <string>

enum class ParseResult {
    Complete,
    Incomplete,
    Error
};

class RespParser {
public:
    RespParser();

    void append(const char* data, std::size_t length);

    ParseResult parse(RespValue& result);

    void reset();

private:
    ParseResult parseValue(
        std::size_t& position,
        RespValue& result
    );

    ParseResult parseSimpleString(
        std::size_t& position,
        RespValue& result
    );

    ParseResult parseError(
        std::size_t& position,
        RespValue& result
    );

    ParseResult parseInteger(
        std::size_t& position,
        RespValue& result
    );

    ParseResult parseBulkString(
        std::size_t& position,
        RespValue& result
    );

    ParseResult parseArray(
        std::size_t& position,
        RespValue& result
    );

    bool readLine(
        std::size_t& position,
        std::string& line
    ) const;

    bool parseNumber(
        const std::string& text,
        long long& value
    ) const;

    std::string buffer_;
};
