#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

constexpr int CLIENT_COUNT = 20;
constexpr int OPERATIONS_PER_CLIENT = 100;

std::atomic<int> successfulOperations{0};
std::atomic<int> failedOperations{0};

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

bool sendAndReceive(
    SOCKET socketHandle,
    const std::string& request,
    const std::string& expected
) {
    int bytesSent = send(
        socketHandle,
        request.data(),
        static_cast<int>(request.size()),
        0
    );

    if (bytesSent == SOCKET_ERROR) {
        return false;
    }

    char buffer[4096];

    int bytesReceived = recv(
        socketHandle,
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

    return response == expected;
}

void runClient(int clientId) {
    SOCKET socketHandle =
        connectToServer();

    if (socketHandle == INVALID_SOCKET) {
        failedOperations +=
            OPERATIONS_PER_CLIENT * 2;

        return;
    }

    for (int i = 0;
         i < OPERATIONS_PER_CLIENT;
         ++i) {

        std::string key =
            "client_" +
            std::to_string(clientId) +
            "_" +
            std::to_string(i);

        std::string value =
            "value_" +
            std::to_string(i);

        // -----------------------------------------------------
        // SET
        // -----------------------------------------------------

        std::string setCommand =
            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n"
            "$" +
            std::to_string(value.size()) +
            "\r\n" +
            value +
            "\r\n";

        bool setSuccess =
            sendAndReceive(
                socketHandle,
                setCommand,
                "+OK\r\n"
            );

        if (setSuccess) {
            ++successfulOperations;
        } else {
            ++failedOperations;
        }

        // -----------------------------------------------------
        // GET
        // -----------------------------------------------------

        std::string getCommand =
            "*2\r\n"
            "$3\r\n"
            "GET\r\n"
            "$" +
            std::to_string(key.size()) +
            "\r\n" +
            key +
            "\r\n";

        std::string expectedResponse =
            "$" +
            std::to_string(value.size()) +
            "\r\n" +
            value +
            "\r\n";

        bool getSuccess =
            sendAndReceive(
                socketHandle,
                getCommand,
                expectedResponse
            );

        if (getSuccess) {
            ++successfulOperations;
        } else {
            ++failedOperations;
        }
    }

    closesocket(socketHandle);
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

    std::cout
        << "Starting concurrency test..."
        << std::endl;

    std::cout
        << "Clients: "
        << CLIENT_COUNT
        << std::endl;

    std::cout
        << "Operations per client: "
        << OPERATIONS_PER_CLIENT
        << std::endl;

    const int totalOperations =
        CLIENT_COUNT *
        OPERATIONS_PER_CLIENT *
        2;

    auto start =
        std::chrono::steady_clock::now();

    // ---------------------------------------------------------
    // Launch clients
    // ---------------------------------------------------------

    std::vector<std::thread> clients;

    clients.reserve(CLIENT_COUNT);

    for (int i = 0;
         i < CLIENT_COUNT;
         ++i) {

        clients.emplace_back(
            runClient,
            i
        );
    }

    // ---------------------------------------------------------
    // Wait for clients
    // ---------------------------------------------------------

    for (auto& client : clients) {
        client.join();
    }

    auto end =
        std::chrono::steady_clock::now();

    std::chrono::duration<double>
        elapsed = end - start;

    // ---------------------------------------------------------
    // Results
    // ---------------------------------------------------------

    std::cout
        << std::endl
        << "========== Results =========="
        << std::endl;

    std::cout
        << "Total operations: "
        << totalOperations
        << std::endl;

    std::cout
        << "Successful operations: "
        << successfulOperations.load()
        << std::endl;

    std::cout
        << "Failed operations: "
        << failedOperations.load()
        << std::endl;

    std::cout
        << "Elapsed time: "
        << elapsed.count()
        << " seconds"
        << std::endl;

    double operationsPerSecond =
        successfulOperations.load() /
        elapsed.count();

    std::cout
        << "Operations/sec: "
        << operationsPerSecond
        << std::endl;

    // ---------------------------------------------------------
    // Validation
    // ---------------------------------------------------------

    if (successfulOperations.load() ==
            totalOperations &&
        failedOperations.load() == 0) {

        std::cout
            << "Concurrency test passed."
            << std::endl;

        WSACleanup();

        return 0;
    }

    std::cout
        << "Concurrency test failed."
        << std::endl;

    WSACleanup();

    return 1;
}