#pragma once

#include "protocol/RespValue.h"

#include <string>

class RespSerializer {
public:
    static std::string serialize(const RespValue& value);

private:
    static std::string serializeSimpleString(
        const RespValue& value
    );

    static std::string serializeError(
        const RespValue& value
    );

    static std::string serializeInteger(
        const RespValue& value
    );

    static std::string serializeBulkString(
        const RespValue& value
    );

    static std::string serializeArray(
        const RespValue& value
    );
};