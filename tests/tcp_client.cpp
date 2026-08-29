#include <iostream>
#include <string>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")


bool sendCommand(
    SOCKET socket,
    const std::string& command,
    const std::string& expected
) {
    int totalSent = 0;

    while (totalSent <
           static_cast<int>(command.size())) {

        int bytesSent = send(
            socket,
            command.data() + totalSent,
            static_cast<int>(
                command.size() - totalSent
            ),
            0
        );

        if (bytesSent == SOCKET_ERROR) {
            std::cerr
                << "Send failed: "
                << WSAGetLastError()
                << std::endl;

            return false;
        }

        totalSent += bytesSent;
    }


    char buffer[4096];

    int bytesReceived = recv(
        socket,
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

    std::string response(
        buffer,
        bytesReceived
    );

    std::cout
        << "Command:\n"
        << command
        << "Response: "
        << response
        << std::endl;

    if (!expected.empty() &&
        response != expected) {

        std::cerr
            << "Unexpected response."
            << std::endl;

        return false;
    }

    return true;
}


int main() {

    // ---------------------------------------------------------
    // Initialize Winsock
    // ---------------------------------------------------------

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


    // ---------------------------------------------------------
    // Create socket
    // ---------------------------------------------------------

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


    // ---------------------------------------------------------
    // Server address
    // ---------------------------------------------------------

    sockaddr_in serverAddress{};

    serverAddress.sin_family =
        AF_INET;

    serverAddress.sin_port =
        htons(6379);

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &serverAddress.sin_addr
    );


    // ---------------------------------------------------------
    // Connect
    // ---------------------------------------------------------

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


    // =========================================================
    // Existing command tests
    // =========================================================

    // ---------------------------------------------------------
    // PING
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*1\r\n"
            "$4\r\n"
            "PING\r\n",

            "+PONG\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // SET name Prashanth
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$4\r\n"
            "name\r\n"
            "$9\r\n"
            "Prashanth\r\n",

            "+OK\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // GET name
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$4\r\n"
            "name\r\n",

            "$9\r\n"
            "Prashanth\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // EXISTS name
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$6\r\n"
            "EXISTS\r\n"
            "$4\r\n"
            "name\r\n",

            ":1\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // DEL name
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$3\r\n"
            "DEL\r\n"
            "$4\r\n"
            "name\r\n",

            ":1\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // GET name after deletion
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$4\r\n"
            "name\r\n",

            "$-1\r\n"
        )) {
        return 1;
    }


    // =========================================================
    // M6: INCR / DECR tests
    // =========================================================

    // ---------------------------------------------------------
    // SET counter 10
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$7\r\n"
            "counter\r\n"
            "$2\r\n"
            "10\r\n",

            "+OK\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // INCR counter -> 11
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$4\r\n"
            "INCR\r\n"
            "$7\r\n"
            "counter\r\n",

            ":11\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // INCR counter -> 12
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$4\r\n"
            "INCR\r\n"
            "$7\r\n"
            "counter\r\n",

            ":12\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // DECR counter -> 11
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$4\r\n"
            "DECR\r\n"
            "$7\r\n"
            "counter\r\n",

            ":11\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // GET counter -> 11
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$7\r\n"
            "counter\r\n",

            "$2\r\n"
            "11\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // Invalid numeric value
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$5\r\n"
            "title\r\n"
            "$5\r\n"
            "hello\r\n",

            "+OK\r\n"
        )) {
        return 1;
    }


    // ---------------------------------------------------------
    // INCR non-numeric value
    // ---------------------------------------------------------

    if (!sendCommand(
            clientSocket,

            "*2\r\n"
            "$4\r\n"
            "INCR\r\n"
            "$5\r\n"
            "title\r\n",

            "-ERR value is not an integer\r\n"
        )) {
        return 1;
    }


    std::cout
        << "All MiniRedis command tests passed."
        << std::endl;


    closesocket(clientSocket);

    WSACleanup();

    return 0;
}