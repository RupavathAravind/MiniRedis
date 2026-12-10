#include "network/ClientSession.h"

#include "protocol/RespSerializer.h"

#include <string>

ClientSession::ClientSession(
    socket_t clientSocket,
    KeyValueStore& store,
    AofManager& aof
)
    : clientSocket_(clientSocket),
      commandHandler_(store, &aof) {
}

socket_t ClientSession::socket() const {
    return clientSocket_;
}

bool ClientSession::onReadable() {
    char buffer[16384];

    int bytesReceived = ::recv(
        clientSocket_,
        buffer,
        static_cast<int>(sizeof(buffer)),
        0
    );

    // 0 = client closed the connection, < 0 = socket error.
    if (bytesReceived <= 0) {
        return false;
    }

    parser_.append(
        buffer,
        static_cast<std::size_t>(bytesReceived)
    );

    std::string responses;

    while (true) {
        RespValue request;

        ParseResult parseResult =
            parser_.parse(request);

        if (parseResult == ParseResult::Incomplete) {
            break;
        }

        if (parseResult == ParseResult::Error) {
            responses += RespSerializer::serialize(
                RespValue::error("ERR protocol error")
            );

            sendAll(clientSocket_, responses);

            return false;
        }

        responses += RespSerializer::serialize(
            commandHandler_.execute(request)
        );
    }

    if (responses.empty()) {
        return true;
    }

    return sendAll(clientSocket_, responses);
}
