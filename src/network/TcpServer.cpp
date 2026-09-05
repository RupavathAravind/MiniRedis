#include "network/TcpServer.h"

#include "protocol/RespParser.h"
#include "protocol/RespValue.h"
#include "command/CommandHandler.h"
#include "network/ClientSession.h"
#include "storage/KeyValueStore.h"
#include "persistence/AofManager.h"

#include <atomic>
#include <iostream>
#include <thread>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

namespace {

std::atomic<bool> serverRunning{true};

SOCKET listeningSocket = INVALID_SOCKET;

TcpServer* activeServer = nullptr;


// ---------------------------------------------------------
// Ctrl+C handler
// ---------------------------------------------------------

BOOL WINAPI consoleHandler(DWORD signal) {

    if (signal == CTRL_C_EVENT) {

        std::cout
            << "\nShutdown signal received."
            << std::endl;

        serverRunning.store(false);

        if (activeServer != nullptr) {
            // The server will perform the actual cleanup.
        }

        if (listeningSocket != INVALID_SOCKET) {

            closesocket(listeningSocket);

            listeningSocket =
                INVALID_SOCKET;
        }

        return TRUE;
    }

    return FALSE;
}

} // namespace


TcpServer::TcpServer(int port)
    : port_(port) {
}


void TcpServer::addClient(
    SOCKET clientSocket
) {
    std::lock_guard<std::mutex> lock(
        clientsMutex_
    );

    clientSockets_.push_back(
        clientSocket
    );
}


void TcpServer::removeClient(
    SOCKET clientSocket
) {
    std::lock_guard<std::mutex> lock(
        clientsMutex_
    );

    for (auto iterator =
             clientSockets_.begin();
         iterator != clientSockets_.end();
         ++iterator) {

        if (*iterator == clientSocket) {

            clientSockets_.erase(
                iterator
            );

            return;
        }
    }
}


void TcpServer::closeAllClients() {

    std::lock_guard<std::mutex> lock(
        clientsMutex_
    );

    for (SOCKET socket :
         clientSockets_) {

        if (socket != INVALID_SOCKET) {

            shutdown(
                socket,
                SD_BOTH
            );

            closesocket(socket);
        }
    }

    clientSockets_.clear();
}


void TcpServer::start() {

    serverRunning.store(true);

    activeServer = this;

    std::cout
        << "MiniRedis TCP server starting on port "
        << port_
        << "..."
        << std::endl;


    // ---------------------------------------------------------
    // 1. Register Ctrl+C handler
    // ---------------------------------------------------------

    if (!SetConsoleCtrlHandler(
            consoleHandler,
            TRUE)) {

        std::cerr
            << "Failed to register console handler."
            << std::endl;

        activeServer = nullptr;

        return;
    }


    // ---------------------------------------------------------
    // 2. Initialize Winsock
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

        SetConsoleCtrlHandler(
            consoleHandler,
            FALSE
        );

        activeServer = nullptr;

        return;
    }

    std::cout
        << "Winsock initialized successfully."
        << std::endl;


    // ---------------------------------------------------------
    // 3. Create server socket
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

        SetConsoleCtrlHandler(
            consoleHandler,
            FALSE
        );

        activeServer = nullptr;

        return;
    }

    listeningSocket = serverSocket;

    std::cout
        << "TCP socket created successfully."
        << std::endl;


    // ---------------------------------------------------------
    // 4. Configure server address
    // ---------------------------------------------------------

    sockaddr_in serverAddress{};

    serverAddress.sin_family =
        AF_INET;

    serverAddress.sin_addr.s_addr =
        htonl(INADDR_ANY);

    serverAddress.sin_port =
        htons(
            static_cast<u_short>(port_)
        );


    // ---------------------------------------------------------
    // 5. Bind
    // ---------------------------------------------------------

    result = bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(
            &serverAddress
        ),
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR) {

        std::cerr
            << "Bind failed with error: "
            << WSAGetLastError()
            << std::endl;

        closesocket(serverSocket);

        listeningSocket =
            INVALID_SOCKET;

        WSACleanup();

        SetConsoleCtrlHandler(
            consoleHandler,
            FALSE
        );

        activeServer = nullptr;

        return;
    }

    std::cout
        << "Server bound to port "
        << port_
        << " successfully."
        << std::endl;


    // ---------------------------------------------------------
    // 6. Listen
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

        listeningSocket =
            INVALID_SOCKET;

        WSACleanup();

        SetConsoleCtrlHandler(
            consoleHandler,
            FALSE
        );

        activeServer = nullptr;

        return;
    }

    std::cout
        << "Server is listening for connections..."
        << std::endl;


    // ---------------------------------------------------------
    // Shared database
    // ---------------------------------------------------------

    KeyValueStore store;

    AofManager aof(
        "appendonly.aof"
    );

    // ---------------------------------------------------------
    // AOF Recovery
    // ---------------------------------------------------------

    std::string persistedCommands;

    if (!aof.load(persistedCommands)) {

        std::cerr
            << "Failed to load AOF file."
            << std::endl;

    } else if (!persistedCommands.empty()) {

        std::cout
            << "AOF file loaded successfully."
            << std::endl;

        RespParser recoveryParser;

        recoveryParser.append(
            persistedCommands.data(),
            persistedCommands.size()
        );

        CommandHandler recoveryHandler(
            store,
            nullptr
        );

        while (true) {

            RespValue request;

            ParseResult parseResult =
                recoveryParser.parse(request);

            if (parseResult ==
                ParseResult::Incomplete) {

                break;
            }

            if (parseResult ==
                ParseResult::Error) {

                std::cerr
                    << "AOF recovery stopped: "
                    << "invalid RESP data."
                    << std::endl;

                break;
            }

            RespValue response =
                recoveryHandler.execute(
                    request
                );

            if (response.type() ==
                RespType::Error) {

                std::cerr
                    << "AOF recovery command failed."
                    << std::endl;
            }
        }

        std::cout
            << "AOF recovery completed."
            << std::endl;
    }

    // ---------------------------------------------------------
    // 7. Accept clients
    // ---------------------------------------------------------

    while (serverRunning.load()) {

        sockaddr_in clientAddress{};

        int clientAddressLength =
            sizeof(clientAddress);

        SOCKET clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(
                &clientAddress
            ),
            &clientAddressLength
        );

        if (clientSocket ==
            INVALID_SOCKET) {

            if (!serverRunning.load()) {
                break;
            }

            std::cerr
                << "Accept failed with error: "
                << WSAGetLastError()
                << std::endl;

            continue;
        }

        std::cout
            << "Client connected."
            << std::endl;


        // -----------------------------------------------------
        // Register client socket
        // -----------------------------------------------------

        addClient(clientSocket);


        // -----------------------------------------------------
        // Create client thread
        // -----------------------------------------------------

        clientThreads_.emplace_back(
            [this, clientSocket, &store, &aof]() {

                ClientSession session(
                    clientSocket,
                    store,
                    aof,

                    [this](SOCKET socket) {

                        removeClient(socket);

                        shutdown(
                            socket,
                            SD_BOTH
                        );

                        closesocket(socket);
                    }
                );

                session.run();
            }
        );
    }


    // ---------------------------------------------------------
    // 8. Stop accepting clients
    // ---------------------------------------------------------

    std::cout
        << "Stopping server..."
        << std::endl;


    if (serverSocket != INVALID_SOCKET) {

        closesocket(serverSocket);

        serverSocket =
            INVALID_SOCKET;

        listeningSocket =
            INVALID_SOCKET;
    }


    // ---------------------------------------------------------
    // 9. Close active client sockets
    // ---------------------------------------------------------

    std::cout
        << "Closing active client connections..."
        << std::endl;

    closeAllClients();


    // ---------------------------------------------------------
    // 10. Wait for client threads
    // ---------------------------------------------------------

    std::cout
        << "Waiting for client threads to finish..."
        << std::endl;

    for (auto& thread :
         clientThreads_) {

        if (thread.joinable()) {
            thread.join();
        }
    }


    // ---------------------------------------------------------
    // 11. Cleanup
    // ---------------------------------------------------------

    clientThreads_.clear();

    WSACleanup();

    SetConsoleCtrlHandler(
        consoleHandler,
        FALSE
    );

    activeServer = nullptr;

    std::cout
        << "MiniRedis server shutdown complete."
        << std::endl;
}