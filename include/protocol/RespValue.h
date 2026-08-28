#pragma once

#include <string>
#include <vector>

enum class RespType {
    SimpleString,
    Error,
    Integer,
    BulkString,
    Null,
    Array
};

class RespValue {
public:
    RespValue();

    static RespValue simpleString(
        const std::string& value
    );

    static RespValue error(
        const std::string& value
    );

    static RespValue integer(
        long long value
    );

    static RespValue bulkString(
        const std::string& value
    );

    static RespValue null();

    static RespValue array(
        const std::vector<RespValue>& values
    );

    RespType type() const;

    const std::string& stringValue() const;

    long long integerValue() const;

    const std::vector<RespValue>& arrayValue() const;

private:
    RespType type_;

    std::string stringValue_;

    long long integerValue_;

    std::vector<RespValue> arrayValue_;
};