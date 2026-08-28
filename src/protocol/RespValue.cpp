#include "protocol/RespValue.h"

RespValue::RespValue()
    : type_(RespType::SimpleString),
      integerValue_(0) {
}

RespValue RespValue::simpleString(
    const std::string& value
) {
    RespValue result;

    result.type_ = RespType::SimpleString;
    result.stringValue_ = value;

    return result;
}

RespValue RespValue::error(
    const std::string& value
) {
    RespValue result;

    result.type_ = RespType::Error;
    result.stringValue_ = value;

    return result;
}

RespValue RespValue::integer(
    long long value
) {
    RespValue result;

    result.type_ = RespType::Integer;
    result.integerValue_ = value;

    return result;
}

RespValue RespValue::bulkString(
    const std::string& value
) {
    RespValue result;

    result.type_ = RespType::BulkString;
    result.stringValue_ = value;

    return result;
}

RespValue RespValue::null() {
    RespValue result;

    result.type_ = RespType::Null;

    return result;
}

RespValue RespValue::array(
    const std::vector<RespValue>& values
) {
    RespValue result;

    result.type_ = RespType::Array;
    result.arrayValue_ = values;

    return result;
}

RespType RespValue::type() const {
    return type_;
}

const std::string& RespValue::stringValue() const {
    return stringValue_;
}

long long RespValue::integerValue() const {
    return integerValue_;
}

const std::vector<RespValue>&
RespValue::arrayValue() const {
    return arrayValue_;
}