#include <chrono>
#include <iostream>
#include <thread>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

int main() {
    WSADATA wsaData;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &wsaData
        ) != 0) {

        std::cerr
            << "WSAStartup failed."
            << std::endl;

        return 1;
    }

    SOCKET socketHandle = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (socketHandle == INVALID_SOCKET) {
        std::cerr
            << "Socket creation failed."
            << std::endl;

        WSACleanup();

        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(6379);

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &serverAddress.sin_addr
    );

    int result = connect(
        socketHandle,
        reinterpret_cast<sockaddr*>(
            &serverAddress
        ),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {
        std::cerr
            << "Connection failed."
            << std::endl;

        closesocket(socketHandle);
        WSACleanup();

        return 1;
    }

    std::cout
        << "Connected to MiniRedis."
        << std::endl;

    std::cout
        << "Keeping connection open."
        << std::endl;

    std::cout
        << "Waiting for server shutdown..."
        << std::endl;

    // Keep the connection open.
    std::this_thread::sleep_for(
        std::chrono::minutes(10)
    );

    closesocket(socketHandle);

    WSACleanup();

    return 0;
}