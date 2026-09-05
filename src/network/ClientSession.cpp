#include "network/ClientSession.h"

#include "command/CommandHandler.h"
#include "protocol/RespParser.h"
#include "protocol/RespSerializer.h"

#include <iostream>
#include <string>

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


ClientSession::ClientSession(
    SOCKET clientSocket,
    KeyValueStore& store,
    AofManager& aof,
    CloseCallback closeCallback
)
    : clientSocket_(clientSocket),
      store_(store),
      aof_(aof),
      closeCallback_(std::move(closeCallback)) {
}


void ClientSession::run() {

    std::cout
        << "Client session started."
        << std::endl;

    RespParser parser;

    CommandHandler commandHandler(
        store_,
        &aof_
    );

    while (true) {

        char buffer[4096];

        int bytesReceived = recv(
            clientSocket_,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived == SOCKET_ERROR) {

            int error =
                WSAGetLastError();

            // WSAENOTSOCK / WSAESHUTDOWN can happen
            // during intentional server shutdown.
            std::cerr
                << "Receive failed with error: "
                << error
                << std::endl;

            break;
        }

        if (bytesReceived == 0) {

            std::cout
                << "Client disconnected."
                << std::endl;

            break;
        }

        parser.append(
            buffer,
            static_cast<std::size_t>(
                bytesReceived
            )
        );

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

                if (!sendAll(
                        clientSocket_,
                        response
                    )) {

                    break;
                }

                break;
            }

            RespValue responseValue =
                commandHandler.execute(
                    request
                );

            std::string response =
                RespSerializer::serialize(
                    responseValue
                );

            if (!sendAll(
                    clientSocket_,
                    response
                )) {

                break;
            }

            std::cout
                << "Processed RESP command."
                << std::endl;
        }
    }

    // ---------------------------------------------------------
    // Notify server that this client is finished.
    // ---------------------------------------------------------

    if (closeCallback_) {
        closeCallback_(clientSocket_);
    }

    // Socket is closed by TcpServer.
    clientSocket_ = INVALID_SOCKET;

    std::cout
        << "Client session ended."
        << std::endl;
}