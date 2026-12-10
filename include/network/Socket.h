#pragma once

// Small portability layer over Winsock (Windows) and POSIX sockets
// (Linux/macOS), so the server builds on both.

#include <cstddef>
#include <string>

#ifdef _WIN32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif

using socket_t = SOCKET;
using pollfd_t = WSAPOLLFD;

constexpr socket_t kInvalidSocket = INVALID_SOCKET;
constexpr int kShutdownBoth = SD_BOTH;
constexpr int kSendFlags = 0;

inline bool initSockets() {
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

inline void cleanupSockets() {
    WSACleanup();
}

inline void closeSocket(socket_t socket) {
    closesocket(socket);
}

inline int lastSocketError() {
    return WSAGetLastError();
}

inline int pollSockets(
    pollfd_t* fds,
    std::size_t count,
    int timeoutMs
) {
    return WSAPoll(
        fds,
        static_cast<ULONG>(count),
        timeoutMs
    );
}

#else

#include <arpa/inet.h>
#include <cerrno>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

using socket_t = int;
using pollfd_t = pollfd;

constexpr socket_t kInvalidSocket = -1;
constexpr int kShutdownBoth = SHUT_RDWR;

#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif

inline bool initSockets() {
    return true;
}

inline void cleanupSockets() {
}

inline void closeSocket(socket_t socket) {
    ::close(socket);
}

inline int lastSocketError() {
    return errno;
}

inline int pollSockets(
    pollfd_t* fds,
    std::size_t count,
    int timeoutMs
) {
    return ::poll(
        fds,
        static_cast<nfds_t>(count),
        timeoutMs
    );
}

#endif

// Sends the whole buffer. Returns false if the connection failed.
inline bool sendAll(
    socket_t socket,
    const std::string& data
) {
    std::size_t totalSent = 0;

    while (totalSent < data.size()) {
        int bytesSent = ::send(
            socket,
            data.data() + totalSent,
            static_cast<int>(data.size() - totalSent),
            kSendFlags
        );

        if (bytesSent <= 0) {
            return false;
        }

        totalSent += static_cast<std::size_t>(bytesSent);
    }

    return true;
}

// Disables Nagle's algorithm so small replies are sent immediately.
inline void setNoDelay(socket_t socket) {
    int enabled = 1;

    setsockopt(
        socket,
        IPPROTO_TCP,
        TCP_NODELAY,
        reinterpret_cast<const char*>(&enabled),
        sizeof(enabled)
    );
}
