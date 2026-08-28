#include <iostream>
#include <string>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

bool sendAndReceive(
    SOCKET clientSocket,
    const std::string& request
) {
    int bytesSent = send(
        clientSocket,
        request.data(),
        static_cast<int>(request.size()),
        0
    );

    if (bytesSent == SOCKET_ERROR) {
        std::cerr
            << "Send failed: "
            << WSAGetLastError()
            << std::endl;

        return false;
    }

    std::cout
        << "Sent "
        << bytesSent
        << " bytes."
        << std::endl;

    char buffer[4096];

    int bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived == SOCKET_ERROR) {
        std::cerr
            << "Receive failed: "
            << WSAGetLastError()
            << std::endl;

        return false;
    }

    if (bytesReceived == 0) {
        std::cerr
            << "Server closed connection."
            << std::endl;

        return false;
    }

    buffer[bytesReceived] = '\0';

    std::cout
        << "Received: "
        << buffer
        << std::endl;

    return true;
}

int main() {
    WSADATA wsaData;

    int result = WSAStartup(
        MAKEWORD(2, 2),
        &wsaData
    );

    if (result != 0) {
        std::cerr
            << "WSAStartup failed."
            << std::endl;

        return 1;
    }

    SOCKET clientSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (clientSocket == INVALID_SOCKET) {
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

    result = connect(
        clientSocket,
        reinterpret_cast<sockaddr*>(
            &serverAddress
        ),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {
        std::cerr
            << "Connection failed: "
            << WSAGetLastError()
            << std::endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    std::cout
        << "Connected to MiniRedis."
        << std::endl;

    // RESP representation of:
    //
    // PING
    //
    // *1\r\n
    // $4\r\n
    // PING\r\n

    const std::string pingRequest =
        "*1\r\n"
        "$4\r\n"
        "PING\r\n";

    if (!sendAndReceive(
            clientSocket,
            pingRequest
        )) {
        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    closesocket(clientSocket);
    WSACleanup();

    std::cout
        << "Client connection closed."
        << std::endl;

    return 0;
}