#pragma once

#include <mutex>
#include <thread>
#include <vector>

#include <winsock2.h>

class TcpServer {
public:
    explicit TcpServer(int port);

    void start();

private:
    void addClient(SOCKET clientSocket);
    void removeClient(SOCKET clientSocket);
    void closeAllClients();

    int port_;

    std::mutex clientsMutex_;

    std::vector<SOCKET> clientSockets_;
    std::vector<std::thread> clientThreads_;
};