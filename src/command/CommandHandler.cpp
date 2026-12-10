#include "command/CommandHandler.h"

#include <charconv>
#include <string>
#include <vector>

CommandHandler::CommandHandler(
    KeyValueStore& store,
    AofManager* aof
)
    : store_(store),
      aof_(aof) {
}


// ============================================================
// COMMAND DISPATCHER
// ============================================================

RespValue CommandHandler::execute(
    const RespValue& request
) {
    if (request.type() != RespType::Array) {
        return RespValue::error(
            "ERR expected array"
        );
    }

    const auto& arguments =
        request.arrayValue();

    if (arguments.empty()) {
        return RespValue::error(
            "ERR empty command"
        );
    }

    if (arguments[0].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR command must be a bulk string"
        );
    }

    std::string command =
        arguments[0].stringValue();

    // Redis commands are case-insensitive.
    for (char& character : command) {
        if (character >= 'a' &&
            character <= 'z') {

            character =
                static_cast<char>(
                    character - 'a' + 'A'
                );
        }
    }

    if (command == "PING") {
        return handlePing(arguments);
    }

    if (command == "SET") {
        return handleSet(arguments);
    }

    if (command == "GET") {
        return handleGet(arguments);
    }

    if (command == "DEL") {
        return handleDel(arguments);
    }

    if (command == "EXISTS") {
        return handleExists(arguments);
    }

    if (command == "INCR") {
        return handleIncr(arguments);
    }

    if (command == "DECR") {
        return handleDecr(arguments);
    }

    if (command == "HSET") {
        return handleHSet(arguments);
    }

    if (command == "HGET") {
        return handleHGet(arguments);
    }

    if (command == "HDEL") {
        return handleHDel(arguments);
    }

    if (command == "HEXISTS") {
        return handleHExists(arguments);
    }

    if (command == "HGETALL") {
        return handleHGetAll(arguments);
    }

    if (command == "HLEN") {
        return handleHLen(arguments);
    }

    if (command == "EXPIRE") {
        return handleExpire(arguments);
    }

    if (command == "TTL") {
        return handleTtl(arguments);
    }

    if (command == "HSET") {
        return handleHSet(arguments);
    }

    if (command == "HGET") {
        return handleHGet(arguments);
    }

    if (command == "HDEL") {
        return handleHDel(arguments);
    }

    if (command == "HEXISTS") {
        return handleHExists(arguments);
    }

    if (command == "HGETALL") {
        return handleHGetAll(arguments);
    }

    if (command == "HLEN") {
        return handleHLen(arguments);
    }

        if (command == "LPUSH") {
        return handleLPush(arguments);
    }

    if (command == "RPUSH") {
        return handleRPush(arguments);
    }

    if (command == "LPOP") {
        return handleLPop(arguments);
    }

    if (command == "RPOP") {
        return handleRPop(arguments);
    }

    if (command == "LLEN") {
        return handleLLen(arguments);
    }

    if (command == "LRANGE") {
        return handleLRange(arguments);
    }

        if (command == "SADD") {
        return handleSAdd(arguments);
    }

    if (command == "SREM") {
        return handleSRem(arguments);
    }

    if (command == "SISMEMBER") {
        return handleSIsMember(arguments);
    }

    if (command == "SMEMBERS") {
        return handleSMembers(arguments);
    }

    if (command == "SCARD") {
        return handleSCard(arguments);
    }

    return RespValue::error(
        "ERR unknown command '" +
        command +
        "'"
    );
}


// ============================================================
// PING
// ============================================================

RespValue CommandHandler::handlePing(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 1) {
        return RespValue::error(
            "ERR wrong number of arguments for 'ping' command"
        );
    }

    return RespValue::simpleString(
        "PONG"
    );
}


// ============================================================
// SET
// ============================================================

RespValue CommandHandler::handleSet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'set' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    if (arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR value must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& value =
        arguments[2].stringValue();

    store_.set(
        key,
        value
    );

    if (aof_ != nullptr) {
        aof_->append(
            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
            "$" +
            std::to_string(value.size()) +
            "\r\n" +
            value +
            "\r\n"
        );
    }

    return RespValue::simpleString("OK");
}


// ============================================================
// GET
// ============================================================

RespValue CommandHandler::handleGet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'get' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::string value;

    bool found =
        store_.get(
            key,
            value
        );

    if (!found) {
        return RespValue::null();
    }

    return RespValue::bulkString(
        value
    );
}


// ============================================================
// DEL
// ============================================================

RespValue CommandHandler::handleDel(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'del' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    bool deleted =
        store_.del(key);

    if (deleted && aof_ != nullptr) {
        aof_->append(
            "*2\r\n"
            "$3\r\n"
            "DEL\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
        );
    }

    return RespValue::integer(
        deleted ? 1 : 0
    );
}


// ============================================================
// EXISTS
// ============================================================

RespValue CommandHandler::handleExists(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'exists' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    bool exists =
        store_.exists(key);

    return RespValue::integer(
        exists ? 1 : 0
    );
}


// ============================================================
// INCR
// ============================================================

RespValue CommandHandler::handleIncr(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'incr' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    long long result = 0;

    bool success =
        store_.increment(
            key,
            result
        );

    if (!success) {
        return RespValue::error(
            "ERR value is not an integer"
        );
    }

    if (aof_ != nullptr) {
        aof_->append(
            "*2\r\n"
            "$4\r\n"
            "INCR\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
        );
    }

    return RespValue::integer(
        result
    );
}


// ============================================================
// DECR
// ============================================================

RespValue CommandHandler::handleDecr(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'decr' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    long long result = 0;

    bool success =
        store_.decrement(
            key,
            result
        );

    if (!success) {
        return RespValue::error(
            "ERR value is not an integer"
        );
    }

    if (aof_ != nullptr) {
        aof_->append(
            "*2\r\n"
            "$4\r\n"
            "DECR\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
        );
    }

    return RespValue::integer(
        result
    );
}


// ============================================================
// EXPIRE
// ============================================================

RespValue CommandHandler::handleExpire(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'expire' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    if (arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR seconds must be an integer"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& secondsText =
        arguments[2].stringValue();

    long long seconds = 0;

    const char* begin =
        secondsText.data();

    const char* end =
        begin + secondsText.size();

    auto parseResult =
        std::from_chars(
            begin,
            end,
            seconds
        );

    if (parseResult.ec != std::errc() ||
        parseResult.ptr != end) {

        return RespValue::error(
            "ERR seconds must be an integer"
        );
    }

    bool success =
        store_.expire(
            key,
            seconds
        );

    if (success && aof_ != nullptr) {
        aof_->append(
            "*3\r\n"
            "$6\r\n"
            "EXPIRE\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
            "$" +
            std::to_string(secondsText.size()) +
            "\r\n" +
            secondsText +
            "\r\n"
        );
    }

    return RespValue::integer(
        success ? 1 : 0
    );
}


// ============================================================
// TTL
// ============================================================

RespValue CommandHandler::handleTtl(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'ttl' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    long long result =
        store_.ttl(key);

    

    return RespValue::integer(
        result
    );
}


// ============================================================
// HSET
// ============================================================

RespValue CommandHandler::handleHSet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 4) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hset' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString ||
        arguments[2].type() !=
        RespType::BulkString ||
        arguments[3].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key, field and value must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& field =
        arguments[2].stringValue();

    const std::string& value =
        arguments[3].stringValue();

    bool success =
        store_.hashSet(
            key,
            field,
            value
        );

    if (!success) {
        return RespValue::error(
            "WRONGTYPE Operation against a key holding the wrong kind of value"
        );
    }

    return RespValue::integer(1);
}


// ============================================================
// HGET
// ============================================================

RespValue CommandHandler::handleHGet(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hget' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString ||
        arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key and field must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& field =
        arguments[2].stringValue();

    std::string value;

    bool found =
        store_.hashGet(
            key,
            field,
            value
        );

    if (!found) {
        return RespValue::null();
    }

    return RespValue::bulkString(
        value
    );
}


// ============================================================
// HDEL
// ============================================================

RespValue CommandHandler::handleHDel(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hdel' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString ||
        arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key and field must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& field =
        arguments[2].stringValue();

    bool deleted =
        store_.hashDelete(
            key,
            field
        );

    return RespValue::integer(
        deleted ? 1 : 0
    );
}


// ============================================================
// HEXISTS
// ============================================================

RespValue CommandHandler::handleHExists(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hexists' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString ||
        arguments[2].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key and field must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& field =
        arguments[2].stringValue();

    bool exists =
        store_.hashExists(
            key,
            field
        );

    return RespValue::integer(
        exists ? 1 : 0
    );
}


// ============================================================
// HGETALL
// ============================================================

RespValue CommandHandler::handleHGetAll(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hgetall' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::vector<std::string> entries =
        store_.hashGetAll(key);

    std::vector<RespValue> values;

    values.reserve(
        entries.size()
    );

    for (const std::string& entry :
         entries) {

        values.push_back(
            RespValue::bulkString(entry)
        );
    }

    return RespValue::array(
        values
    );
}


// ============================================================
// HLEN
// ============================================================

RespValue CommandHandler::handleHLen(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'hlen' command"
        );
    }

    if (arguments[1].type() !=
        RespType::BulkString) {

        return RespValue::error(
            "ERR hash key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::size_t size =
        store_.hashSize(key);

    return RespValue::integer(
        static_cast<long long>(size)
    );
}

// ============================================================
// LPUSH
// ============================================================

RespValue CommandHandler::handleLPush(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'lpush' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString ||
        arguments[2].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key and value must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& value =
        arguments[2].stringValue();

    store_.listPushFront(
        key,
        value
    );

    return RespValue::integer(
        static_cast<long long>(
            store_.listSize(key)
        )
    );
}


// ============================================================
// RPUSH
// ============================================================

RespValue CommandHandler::handleRPush(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'rpush' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString ||
        arguments[2].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key and value must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& value =
        arguments[2].stringValue();

    store_.listPushBack(
        key,
        value
    );

    return RespValue::integer(
        static_cast<long long>(
            store_.listSize(key)
        )
    );
}


// ============================================================
// LPOP
// ============================================================

RespValue CommandHandler::handleLPop(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'lpop' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::string value;

    bool success =
        store_.listPopFront(
            key,
            value
        );

    if (!success) {
        return RespValue::null();
    }

    return RespValue::bulkString(
        value
    );
}


// ============================================================
// RPOP
// ============================================================

RespValue CommandHandler::handleRPop(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'rpop' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::string value;

    bool success =
        store_.listPopBack(
            key,
            value
        );

    if (!success) {
        return RespValue::null();
    }

    return RespValue::bulkString(
        value
    );
}


// ============================================================
// LLEN
// ============================================================

RespValue CommandHandler::handleLLen(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'llen' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    return RespValue::integer(
        static_cast<long long>(
            store_.listSize(key)
        )
    );
}


// ============================================================
// LRANGE
// ============================================================

RespValue CommandHandler::handleLRange(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 4) {
        return RespValue::error(
            "ERR wrong number of arguments for 'lrange' command"
        );
    }

    if (arguments[1].type() != RespType::BulkString ||
        arguments[2].type() != RespType::BulkString ||
        arguments[3].type() != RespType::BulkString) {
        return RespValue::error(
            "ERR key, start and stop must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    const std::string& startText =
        arguments[2].stringValue();

    const std::string& stopText =
        arguments[3].stringValue();

    long long start = 0;
    long long stop = 0;

    auto startResult =
        std::from_chars(
            startText.data(),
            startText.data() + startText.size(),
            start
        );

    auto stopResult =
        std::from_chars(
            stopText.data(),
            stopText.data() + stopText.size(),
            stop
        );

    if (startResult.ec != std::errc() ||
        startResult.ptr !=
            startText.data() + startText.size()) {
        return RespValue::error(
            "ERR start is not an integer"
        );
    }

    if (stopResult.ec != std::errc() ||
        stopResult.ptr !=
            stopText.data() + stopText.size()) {
        return RespValue::error(
            "ERR stop is not an integer"
        );
    }

    std::vector<std::string> values =
        store_.listRange(
            key,
            start,
            stop
        );

    std::vector<RespValue> result;

    result.reserve(
        values.size()
    );

    for (const auto& value : values) {
        result.push_back(
            RespValue::bulkString(value)
        );
    }

    return RespValue::array(
        result
    );
}

// ============================================================
// Set commands
// ============================================================
//
// arguments[0] is the command name, arguments[1] is the key,
// and any remaining arguments are set members.

namespace {

bool allBulkStrings(
    const std::vector<RespValue>& arguments
) {
    for (std::size_t i = 1; i < arguments.size(); ++i) {
        if (arguments[i].type() != RespType::BulkString) {
            return false;
        }
    }

    return true;
}

} // namespace

RespValue CommandHandler::handleSAdd(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() < 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'sadd' command"
        );
    }

    if (!allBulkStrings(arguments)) {
        return RespValue::error(
            "ERR key and members must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::size_t added = 0;

    for (std::size_t i = 2; i < arguments.size(); ++i) {
        added += store_.setAdd(
            key,
            arguments[i].stringValue()
        );
    }

    return RespValue::integer(
        static_cast<long long>(added)
    );
}

RespValue CommandHandler::handleSRem(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() < 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'srem' command"
        );
    }

    if (!allBulkStrings(arguments)) {
        return RespValue::error(
            "ERR key and members must be bulk strings"
        );
    }

    const std::string& key =
        arguments[1].stringValue();

    std::size_t removed = 0;

    for (std::size_t i = 2; i < arguments.size(); ++i) {
        removed += store_.setRemove(
            key,
            arguments[i].stringValue()
        );
    }

    return RespValue::integer(
        static_cast<long long>(removed)
    );
}

RespValue CommandHandler::handleSIsMember(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 3) {
        return RespValue::error(
            "ERR wrong number of arguments for 'sismember' command"
        );
    }

    if (!allBulkStrings(arguments)) {
        return RespValue::error(
            "ERR key and member must be bulk strings"
        );
    }

    bool exists = store_.setIsMember(
        arguments[1].stringValue(),
        arguments[2].stringValue()
    );

    return RespValue::integer(
        exists ? 1 : 0
    );
}

RespValue CommandHandler::handleSMembers(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'smembers' command"
        );
    }

    if (!allBulkStrings(arguments)) {
        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    std::vector<std::string> members =
        store_.setMembers(
            arguments[1].stringValue()
        );

    std::vector<RespValue> response;

    response.reserve(
        members.size()
    );

    for (const auto& member : members) {
        response.push_back(
            RespValue::bulkString(member)
        );
    }

    return RespValue::array(response);
}

RespValue CommandHandler::handleSCard(
    const std::vector<RespValue>& arguments
) {
    if (arguments.size() != 2) {
        return RespValue::error(
            "ERR wrong number of arguments for 'scard' command"
        );
    }

    if (!allBulkStrings(arguments)) {
        return RespValue::error(
            "ERR key must be a bulk string"
        );
    }

    return RespValue::integer(
        static_cast<long long>(
            store_.setSize(
                arguments[1].stringValue()
            )
        )
    );
}
