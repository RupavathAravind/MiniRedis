#include <iostream>
#include <string>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

bool sendCommand(
    SOCKET socket,
    const std::string& request,
    const std::string& expected
) {
    int bytesSent = send(
        socket,
        request.data(),
        static_cast<int>(request.size()),
        0
    );

    if (bytesSent == SOCKET_ERROR) {
        return false;
    }

    char buffer[4096];

    int bytesReceived = recv(
        socket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived <= 0) {
        return false;
    }

    buffer[bytesReceived] = '\0';

    std::string response(
        buffer,
        bytesReceived
    );

    std::cout
        << "Response: "
        << response
        << std::endl;

    return response == expected;
}

SOCKET connectToServer() {
    SOCKET socketHandle = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (socketHandle == INVALID_SOCKET) {
        return INVALID_SOCKET;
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
        closesocket(socketHandle);
        return INVALID_SOCKET;
    }

    return socketHandle;
}

int main() {
    WSADATA wsaData;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &wsaData
        ) != 0) {
        return 1;
    }

    // ========================================================
    // Client A
    // ========================================================

    SOCKET clientA =
        connectToServer();

    if (clientA == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    std::cout
        << "Client A connected."
        << std::endl;

    bool setSuccess =
        sendCommand(
            clientA,

            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$4\r\n"
            "user\r\n"
            "$5\r\n"
            "Alice\r\n",

            "+OK\r\n"
        );

    closesocket(clientA);

    if (!setSuccess) {
        std::cerr
            << "Client A SET failed."
            << std::endl;

        WSACleanup();
        return 1;
    }

    std::cout
        << "Client A successfully stored user=Alice."
        << std::endl;

    // ========================================================
    // Client B
    // ========================================================

    SOCKET clientB =
        connectToServer();

    if (clientB == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    std::cout
        << "Client B connected."
        << std::endl;

    bool getSuccess =
        sendCommand(
            clientB,

            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$4\r\n"
            "user\r\n",

            "$5\r\n"
            "Alice\r\n"
        );

    closesocket(clientB);

    if (!getSuccess) {
        std::cerr
            << "Client B GET failed."
            << std::endl;

        WSACleanup();
        return 1;
    }

    std::cout
        << "Client B successfully read user=Alice."
        << std::endl;

    // ========================================================
    // Result
    // ========================================================

    std::cout
        << "Shared state test passed."
        << std::endl;

    WSACleanup();

    return 0;
}