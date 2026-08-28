#pragma once

#include "protocol/RespValue.h"

class CommandHandler {
public:
    static RespValue execute(const RespValue& request);
};