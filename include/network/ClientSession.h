#pragma once

#include "command/CommandHandler.h"
#include "network/Socket.h"
#include "persistence/AofManager.h"
#include "protocol/RespParser.h"
#include "storage/KeyValueStore.h"

// State for one connected client: its socket, its RESP parse buffer and
// its command handler. The owning worker thread calls onReadable() when
// poll() reports data on the socket.
class ClientSession {
public:
    ClientSession(
        socket_t clientSocket,
        KeyValueStore& store,
        AofManager& aof
    );

    ClientSession(const ClientSession&) = delete;
    ClientSession& operator=(const ClientSession&) = delete;

    // Reads the available bytes, runs every complete command and sends the
    // replies (pipelined commands are answered in one send).
    // Returns false when the connection should be closed.
    bool onReadable();

    socket_t socket() const;

private:
    socket_t clientSocket_;

    RespParser parser_;

    CommandHandler commandHandler_;
};
