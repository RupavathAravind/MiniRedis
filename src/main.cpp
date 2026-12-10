#include "network/TcpServer.h"

#include <cstdlib>
#include <iostream>

// Usage: miniredis [port] [worker_threads]
int main(int argc, char* argv[]) {
    int port = 6379;
    std::size_t workers = 0;

    if (argc > 1) {
        port = std::atoi(argv[1]);
    }

    if (argc > 2) {
        workers = static_cast<std::size_t>(std::atoi(argv[2]));
    }

    if (port <= 0 || port > 65535) {
        std::cerr << "Invalid port: " << argv[1] << std::endl;
        return 1;
    }

    TcpServer server(port, workers);

    return server.start() ? 0 : 1;
}
