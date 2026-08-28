#include "network/TcpServer.h"

#include <iostream>

TcpServer::TcpServer(int port)
    : port_(port) {
}

void TcpServer::start() {
    std::cout << "MiniRedis TCP server starting on port "
              << port_ << "..." << std::endl;
}