#pragma once

// Minimal blocking RESP client used by the integration test and the
// benchmark. Works on Windows and POSIX through network/Socket.h.

#include "network/Socket.h"

#include <cstring>
#include <string>
#include <vector>

class RespClient {
public:
    RespClient() = default;

    ~RespClient() {
        close();
    }

    RespClient(const RespClient&) = delete;
    RespClient& operator=(const RespClient&) = delete;

    bool connect(const std::string& host, int port) {
        socket_ = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (socket_ == kInvalidSocket) {
            return false;
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<unsigned short>(port));

        if (inet_pton(AF_INET, host.c_str(), &address.sin_addr) != 1) {
            close();
            return false;
        }

        if (::connect(
                socket_,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) != 0) {
            close();
            return false;
        }

        setNoDelay(socket_);

        return true;
    }

    void close() {
        if (socket_ != kInvalidSocket) {
            closeSocket(socket_);
            socket_ = kInvalidSocket;
        }
    }

    static std::string encode(const std::vector<std::string>& parts) {
        std::string command = "*" + std::to_string(parts.size()) + "\r\n";

        for (const auto& part : parts) {
            command += "$" + std::to_string(part.size()) + "\r\n";
            command += part;
            command += "\r\n";
        }

        return command;
    }

    bool sendRaw(const std::string& data) {
        return sendAll(socket_, data);
    }

    // Reads one complete reply and returns it raw (including CRLFs).
    // Supports simple strings, errors, integers, bulk strings and flat
    // arrays of bulk strings. Returns false on a closed connection.
    bool readReply(std::string& reply) {
        reply.clear();

        std::string line;

        if (!readLine(line)) {
            return false;
        }

        reply = line + "\r\n";

        if (line.empty()) {
            return false;
        }

        if (line[0] == '$') {
            long long length = std::stoll(line.substr(1));

            if (length >= 0) {
                std::string data;

                if (!readExact(static_cast<std::size_t>(length) + 2, data)) {
                    return false;
                }

                reply += data;
            }
        } else if (line[0] == '*') {
            long long count = std::stoll(line.substr(1));

            for (long long i = 0; i < count; ++i) {
                std::string element;

                if (!readReply(element)) {
                    return false;
                }

                reply += element;
            }
        }

        return true;
    }

    // Sends one command and waits for its reply.
    bool call(const std::vector<std::string>& parts, std::string& reply) {
        return sendRaw(encode(parts)) && readReply(reply);
    }

private:
    bool fill() {
        char chunk[16384];

        int received = ::recv(
            socket_,
            chunk,
            static_cast<int>(sizeof(chunk)),
            0
        );

        if (received <= 0) {
            return false;
        }

        buffer_.append(chunk, static_cast<std::size_t>(received));

        return true;
    }

    bool readLine(std::string& line) {
        while (true) {
            std::size_t end = buffer_.find("\r\n", position_);

            if (end != std::string::npos) {
                line = buffer_.substr(position_, end - position_);
                position_ = end + 2;
                compact();
                return true;
            }

            if (!fill()) {
                return false;
            }
        }
    }

    bool readExact(std::size_t count, std::string& data) {
        while (buffer_.size() - position_ < count) {
            if (!fill()) {
                return false;
            }
        }

        data = buffer_.substr(position_, count);
        position_ += count;
        compact();

        return true;
    }

    void compact() {
        if (position_ > 65536 || position_ == buffer_.size()) {
            buffer_.erase(0, position_);
            position_ = 0;
        }
    }

    socket_t socket_ = kInvalidSocket;
    std::string buffer_;
    std::size_t position_ = 0;
};
