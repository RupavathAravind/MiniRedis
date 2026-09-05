#include "command/CommandHandler.h"
#include "persistence/AofManager.h"
#include "protocol/RespParser.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <string>

int main() {

    const std::string filename =
        "aof_recovery_test.aof";

    std::remove(filename.c_str());

    // --------------------------------------------------------
    // 1. Create database and AOF
    // --------------------------------------------------------

    KeyValueStore store;

    AofManager aof(filename);

    CommandHandler handler(
        store,
        &aof
    );

    // --------------------------------------------------------
    // 2. Execute commands
    // --------------------------------------------------------

    RespParser parser;

    const std::string setCommand =
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$4\r\n"
        "user\r\n"
        "$5\r\n"
        "Alice\r\n";

    parser.append(
        setCommand.data(),
        setCommand.size()
    );

    RespValue request;

    assert(
        parser.parse(request) ==
        ParseResult::Complete
    );

    handler.execute(request);

    const std::string incrCommand =
        "*2\r\n"
        "$4\r\n"
        "INCR\r\n"
        "$7\r\n"
        "counter\r\n";

    parser.append(
        incrCommand.data(),
        incrCommand.size()
    );

    assert(
        parser.parse(request) ==
        ParseResult::Complete
    );

    handler.execute(request);

    // --------------------------------------------------------
    // 3. Verify AOF was written
    // --------------------------------------------------------

    std::string contents;

    assert(
        aof.load(contents)
    );

    assert(
        !contents.empty()
    );

    // --------------------------------------------------------
    // 4. Simulate restart
    // --------------------------------------------------------

    KeyValueStore recoveredStore;

    AofManager recoveryAof(filename);

    std::string persistedCommands;

    assert(
        recoveryAof.load(
            persistedCommands
        )
    );

    RespParser recoveryParser;

    recoveryParser.append(
        persistedCommands.data(),
        persistedCommands.size()
    );

    CommandHandler recoveryHandler(
        recoveredStore,
        nullptr
    );

    // --------------------------------------------------------
    // 5. Replay AOF
    // --------------------------------------------------------

    while (true) {

        RespValue recoveredRequest;

        ParseResult result =
            recoveryParser.parse(
                recoveredRequest
            );

        if (result ==
            ParseResult::Incomplete) {

            break;
        }

        assert(
            result ==
            ParseResult::Complete
        );

        RespValue response =
            recoveryHandler.execute(
                recoveredRequest
            );

        assert(
            response.type() !=
            RespType::Error
        );
    }

    // --------------------------------------------------------
    // 6. Verify recovered state
    // --------------------------------------------------------

    std::string value;

    assert(
        recoveredStore.get(
            "user",
            value
        )
    );

    assert(
        value == "Alice"
    );

    assert(
        recoveredStore.get(
            "counter",
            value
        )
    );

    assert(
        value == "1"
    );

    std::remove(
        filename.c_str()
    );

    std::cout
        << "AOF recovery test passed."
        << std::endl;

    return 0;
}