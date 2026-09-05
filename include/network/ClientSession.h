#pragma once

#include "storage/KeyValueStore.h"
#include "persistence/AofManager.h"

#include <functional>

#include <winsock2.h>

class ClientSession {
public:
    using CloseCallback =
        std::function<void(SOCKET)>;

    ClientSession(
        SOCKET clientSocket,
        KeyValueStore& store,
        AofManager& aof,
        CloseCallback closeCallback
    );

    void run();

private:
    SOCKET clientSocket_;

    KeyValueStore& store_;

    AofManager& aof_;

    CloseCallback closeCallback_;
};