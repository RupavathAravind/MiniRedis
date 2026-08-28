#include "network/TcpServer.h"

int main() {
    TcpServer server(6379);
    server.start();

    return 0;
}