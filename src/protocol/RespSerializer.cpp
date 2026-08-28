#include "protocol/RespSerializer.h"

#include <string>

std::string RespSerializer::serialize(
    const RespValue& value
) {
    switch (value.type()) {
        case RespType::SimpleString:
            return serializeSimpleString(value);

        case RespType::Error:
            return serializeError(value);

        case RespType::Integer:
            return serializeInteger(value);

        case RespType::BulkString:
            return serializeBulkString(value);

        case RespType::Null:
            return "$-1\r\n";
            
        case RespType::Array:
            return serializeArray(value);

        
    }

    return "";
}

std::string RespSerializer::serializeSimpleString(
    const RespValue& value
) {
    return "+" + value.stringValue() + "\r\n";
}

std::string RespSerializer::serializeError(
    const RespValue& value
) {
    return "-" + value.stringValue() + "\r\n";
}

std::string RespSerializer::serializeInteger(
    const RespValue& value
) {
    return ":" +
           std::to_string(value.integerValue()) +
           "\r\n";
}

std::string RespSerializer::serializeBulkString(
    const RespValue& value
) {
    const std::string& data = value.stringValue();

    return "$" +
           std::to_string(data.size()) +
           "\r\n" +
           data +
           "\r\n";
}

std::string RespSerializer::serializeArray(
    const RespValue& value
) {
    const auto& values = value.arrayValue();

    std::string result;

    result += "*";
    result += std::to_string(values.size());
    result += "\r\n";

    for (const auto& element : values) {
        result += serialize(element);
    }

    return result;
}