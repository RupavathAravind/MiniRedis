#include "protocol/RespParser.h"

#include <charconv>
#include <limits>
#include <utility>

RespParser::RespParser() {
}

void RespParser::append(
    const char* data,
    std::size_t length
) {
    buffer_.append(data, length);
}

ParseResult RespParser::parse(
    RespValue& result
) {
    if (buffer_.empty()) {
        return ParseResult::Incomplete;
    }

    std::size_t position = 0;

    ParseResult status = parseValue(
        position,
        result
    );

    if (status == ParseResult::Complete) {
        buffer_.erase(0, position);
    }

    return status;
}

void RespParser::reset() {
    buffer_.clear();
}

ParseResult RespParser::parseValue(
    std::size_t& position,
    RespValue& result
) {
    if (position >= buffer_.size()) {
        return ParseResult::Incomplete;
    }

    char type = buffer_[position];

    switch (type) {
        case '+':
            return parseSimpleString(position, result);

        case '-':
            return parseError(position, result);

        case ':':
            return parseInteger(position, result);

        case '$':
            return parseBulkString(position, result);

        case '*':
            return parseArray(position, result);

        default:
            return ParseResult::Error;
    }
}

ParseResult RespParser::parseSimpleString(
    std::size_t& position,
    RespValue& result
) {
    ++position;

    std::string line;

    if (!readLine(position, line)) {
        return ParseResult::Incomplete;
    }

    result = RespValue::simpleString(line);

    return ParseResult::Complete;
}

ParseResult RespParser::parseError(
    std::size_t& position,
    RespValue& result
) {
    ++position;

    std::string line;

    if (!readLine(position, line)) {
        return ParseResult::Incomplete;
    }

    result = RespValue::error(line);

    return ParseResult::Complete;
}

ParseResult RespParser::parseInteger(
    std::size_t& position,
    RespValue& result
) {
    ++position;

    std::string line;

    if (!readLine(position, line)) {
        return ParseResult::Incomplete;
    }

    long long value = 0;

    if (!parseNumber(line, value)) {
        return ParseResult::Error;
    }

    result = RespValue::integer(value);

    return ParseResult::Complete;
}

ParseResult RespParser::parseBulkString(
    std::size_t& position,
    RespValue& result
) {
    ++position;

    std::string lengthLine;

    if (!readLine(position, lengthLine)) {
        return ParseResult::Incomplete;
    }

    long long length = 0;

    if (!parseNumber(lengthLine, length)) {
        return ParseResult::Error;
    }

    // Null bulk strings are not supported yet.
    if (length == -1) {
        result = RespValue::null();
        return ParseResult::Complete;
    }

    // Negative lengths other than -1 are invalid.
    if (length < 0) {
        return ParseResult::Error;
    }

    std::size_t dataLength =
        static_cast<std::size_t>(length);

    // Make sure the complete bulk string is available:
    //
    // <data><CR><LF>
    //
    if (buffer_.size() - position <
        dataLength + 2) {
        return ParseResult::Incomplete;
    }

    // Verify the trailing CRLF.
    if (buffer_[position + dataLength] != '\r' ||
        buffer_[position + dataLength + 1] != '\n') {
        return ParseResult::Error;
    }

    std::string value =
        buffer_.substr(position, dataLength);

    position += dataLength + 2;

    result = RespValue::bulkString(value);

    return ParseResult::Complete;
}

ParseResult RespParser::parseArray(
    std::size_t& position,
    RespValue& result
) {
    ++position;

    std::string countLine;

    if (!readLine(position, countLine)) {
        return ParseResult::Incomplete;
    }

    long long count = 0;

    if (!parseNumber(countLine, count)) {
        return ParseResult::Error;
    }

    // Null arrays are not supported yet.
    if (count == -1) {
        return ParseResult::Error;
    }

    if (count < 0) {
        return ParseResult::Error;
    }

    std::vector<RespValue> values;

    values.reserve(
        static_cast<std::size_t>(count)
    );

    for (long long i = 0; i < count; ++i) {
        RespValue element;

        ParseResult status = parseValue(
            position,
            element
        );

        if (status != ParseResult::Complete) {
            return status;
        }

        values.push_back(
            std::move(element)
        );
    }

    result = RespValue::array(values);

    return ParseResult::Complete;
}

bool RespParser::readLine(
    std::size_t& position,
    std::string& line
) const {
    std::size_t end =
        buffer_.find("\r\n", position);

    if (end == std::string::npos) {
        return false;
    }

    line = buffer_.substr(
        position,
        end - position
    );

    position = end + 2;

    return true;
}

bool RespParser::parseNumber(
    const std::string& text,
    long long& value
) const {
    if (text.empty()) {
        return false;
    }

    const char* begin = text.data();
    const char* end =
        text.data() + text.size();

    auto result = std::from_chars(
        begin,
        end,
        value
    );

    return result.ec == std::errc() &&
           result.ptr == end;
}