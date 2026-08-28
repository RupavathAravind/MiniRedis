#include "network/TcpServer.h"

#include "command/CommandHandler.h"
#include "protocol/RespParser.h"
#include "protocol/RespSerializer.h"

#include <iostream>
#include <string>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "storage/KeyValueStore.h"

#pragma comment(lib, "Ws2_32.lib")

namespace {

bool sendAll(
    SOCKET socket,
    const std::string& data
) {
    std::size_t totalSent = 0;

    while (totalSent < data.size()) {
        int bytesSent = send(
            socket,
            data.data() + totalSent,
            static_cast<int>(
                data.size() - totalSent
            ),
            0
        );

        if (bytesSent == SOCKET_ERROR) {
            std::cerr
                << "Send failed with error: "
                << WSAGetLastError()
                << std::endl;

            return false;
        }

        totalSent +=
            static_cast<std::size_t>(
                bytesSent
            );
    }

    return true;
}

} // namespace

TcpServer::TcpServer(int port)
    : port_(port) {
}

void TcpServer::start() {
    std::cout
        << "MiniRedis TCP server starting on port "
        << port_
        << "..."
        << std::endl;

    // ---------------------------------------------------------
    // 1. Initialize Winsock
    // ---------------------------------------------------------

    WSADATA wsaData;

    int result = WSAStartup(
        MAKEWORD(2, 2),
        &wsaData
    );

    if (result != 0) {
        std::cerr
            << "WSAStartup failed with error: "
            << result
            << std::endl;
        return;
    }

    std::cout
        << "Winsock initialized successfully."
        << std::endl;

    // ---------------------------------------------------------
    // 2. Create TCP socket
    // ---------------------------------------------------------

    SOCKET serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET) {
        std::cerr
            << "Socket creation failed with error: "
            << WSAGetLastError()
            << std::endl;

        WSACleanup();
        return;
    }

    std::cout
        << "TCP socket created successfully."
        << std::endl;

    // ---------------------------------------------------------
    // 3. Configure server address
    // ---------------------------------------------------------

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr =
        htonl(INADDR_ANY);

    serverAddress.sin_port =
        htons(static_cast<u_short>(port_));

    // ---------------------------------------------------------
    // 4. Bind
    // ---------------------------------------------------------

    result = bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {
        std::cerr
            << "Bind failed with error: "
            << WSAGetLastError()
            << std::endl;

        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    std::cout
        << "Server bound to port "
        << port_
        << " successfully."
        << std::endl;

    // ---------------------------------------------------------
    // 5. Listen
    // ---------------------------------------------------------

    result = listen(
        serverSocket,
        SOMAXCONN
    );

    if (result == SOCKET_ERROR) {
        std::cerr
            << "Listen failed with error: "
            << WSAGetLastError()
            << std::endl;

        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    std::cout
        << "Server is listening for connections..."
        << std::endl;


    // Shared database for all clients.
    KeyValueStore store;
    CommandHandler commandHandler(store);
    // ---------------------------------------------------------
    // 6. Accept clients
    // ---------------------------------------------------------

    while (true) {
        sockaddr_in clientAddress{};
        int clientAddressLength =
            sizeof(clientAddress);

        SOCKET clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressLength
        );

        if (clientSocket == INVALID_SOCKET) {
            std::cerr
                << "Accept failed with error: "
                << WSAGetLastError()
                << std::endl;

            continue;
        }

        std::cout
            << "Client connected successfully."
            << std::endl;

        // -----------------------------------------------------
        // 7. RESP parser for this client
        // -----------------------------------------------------

        RespParser parser;

        while (true) {
            char buffer[4096];

            int bytesReceived = recv(
                clientSocket,
                buffer,
                sizeof(buffer),
                0
            );

            if (bytesReceived == SOCKET_ERROR) {
                std::cerr
                    << "Receive failed with error: "
                    << WSAGetLastError()
                    << std::endl;

                break;
            }

            if (bytesReceived == 0) {
                std::cout
                    << "Client disconnected."
                    << std::endl;

                break;
            }

            // -------------------------------------------------
            // Add received bytes to RESP parser.
            // -------------------------------------------------

            parser.append(
                buffer,
                static_cast<std::size_t>(
                    bytesReceived
                )
            );

            // -------------------------------------------------
            // Parse every complete request currently available.
            // -------------------------------------------------

            while (true) {
                RespValue request;

                ParseResult parseResult =
                    parser.parse(request);

                if (parseResult ==
                    ParseResult::Incomplete) {
                    break;
                }

                if (parseResult ==
                    ParseResult::Error) {

                    RespValue error =
                        RespValue::error(
                            "ERR protocol error"
                        );

                    std::string response =
                        RespSerializer::serialize(
                            error
                        );

                    sendAll(
                        clientSocket,
                        response
                    );

                    break;
                }

                // -------------------------------------------------
                // Execute command.
                // -------------------------------------------------

                RespValue responseValue =
                    commandHandler.execute(
                        request
                    );

                // -------------------------------------------------
                // Serialize response.
                // -------------------------------------------------

                std::string response =
                    RespSerializer::serialize(
                        responseValue
                    );

                // -------------------------------------------------
                // Send response.
                // -------------------------------------------------

                if (!sendAll(
                        clientSocket,
                        response
                    )) {
                    break;
                }

                std::cout
                    << "Processed RESP command."
                    << std::endl;
            }
        }

        closesocket(clientSocket);

        std::cout
            << "Client connection closed."
            << std::endl;
    }

    closesocket(serverSocket);
    WSACleanup();
}