#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

bool sendAndReceive(
    SOCKET clientSocket,
    const std::string& message
) {
    // Send message.
    int bytesSent = send(
        clientSocket,
        message.c_str(),
        static_cast<int>(message.size()),
        0
    );

    if (bytesSent == SOCKET_ERROR) {
        std::cerr << "Send failed: "
                  << WSAGetLastError() << std::endl;
        return false;
    }

    std::cout << "Sent "
              << bytesSent
              << " bytes: "
              << message
              << std::endl;

    // Receive response.
    char buffer[4096];

    int bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived == SOCKET_ERROR) {
        std::cerr << "Receive failed: "
                  << WSAGetLastError() << std::endl;
        return false;
    }

    if (bytesReceived == 0) {
        std::cerr << "Server closed the connection."
                  << std::endl;
        return false;
    }

    buffer[bytesReceived] = '\0';

    std::cout << "Received "
              << bytesReceived
              << " bytes from server: "
              << buffer
              << std::endl;

    return true;
}

int main() {
    // Initialize Winsock.
    WSADATA wsaData;

    int result = WSAStartup(
        MAKEWORD(2, 2),
        &wsaData
    );

    if (result != 0) {
        std::cerr << "WSAStartup failed: "
                  << result << std::endl;
        return 1;
    }

    // Create client socket.
    SOCKET clientSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: "
                  << WSAGetLastError() << std::endl;

        WSACleanup();
        return 1;
    }

    // Configure server address.
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(6379);

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &serverAddress.sin_addr
    );

    // Connect to MiniRedis.
    result = connect(
        clientSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {
        std::cerr << "Connection failed: "
                  << WSAGetLastError() << std::endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Connected to MiniRedis."
              << std::endl;

    // Send multiple messages over the same TCP connection.
    if (!sendAndReceive(clientSocket, "HELLO")) {
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (!sendAndReceive(clientSocket, "MINIREDIS")) {
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (!sendAndReceive(clientSocket, "THIRD MESSAGE")) {
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Close connection.
    closesocket(clientSocket);
    WSACleanup();

    std::cout << "Client connection closed."
              << std::endl;

    return 0;
}