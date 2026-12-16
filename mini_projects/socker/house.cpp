#include <iostream>
#include <string>
#include <unordered_map>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "protocol.h"

struct SockAddrMapper {
    bool operator()(const sockaddr_in& lhs, const sockaddr_in& rhs) const noexcept {
        return lhs.sin_addr.s_addr == rhs.sin_addr.s_addr && lhs.sin_port == rhs.sin_port;
    }

    std::size_t operator()(const sockaddr_in& sa) const noexcept {
        std::size_t h1 = std::hash<uint32_t>{}(sa.sin_addr.s_addr);
        std::size_t h2 = std::hash<uint32_t>{}(sa.sin_port);

        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

using SockAddrMap = std::unordered_map<
    sockaddr_in,
    std::string,
    SockAddrMapper,
    SockAddrMapper
>;

using namespace socker;

int main(void) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr {
        .sin_family = AF_INET,
        .sin_port = htons(5000),
        .sin_addr = {.s_addr = INADDR_ANY},
    };

    bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    SockAddrMap player_map;

    while (true) {
        std::array<std::byte, 1024> buffer;

        sockaddr_in sender;
        socklen_t sender_len = sizeof(sender);

        ssize_t n = recvfrom(
            fd,
            &buffer,
            sizeof(buffer),
            0,
            reinterpret_cast<sockaddr*>(&sender),
            &sender_len
        );

        char sender_ip[INET_ADDRSTRLEN];

        inet_ntop(
            AF_INET,
            &sender.sin_addr,
            sender_ip,
            sizeof(sender_ip)
        );

        std::cout << sender_ip << ":" << ntohs(sender.sin_port) << " sent: " << n << " bytes\n";

        auto message_type = static_cast<MessageType>(buffer[0]);

        switch (message_type) {
            case MessageType::LeaveServer: {
                auto it = player_map.find(sender);
                if (it != player_map.end()) {
                    std::string name = std::move(it->second);
                    player_map.erase(it);

                    for (const auto& [addr, _] : player_map) {
                        std::string goodbye = std::format("{} left the server", name);
                        sendto(
                            fd,
                            goodbye.data(),
                            goodbye.size(),
                            0,
                            reinterpret_cast<const sockaddr*>(&addr),
                            sizeof(addr)
                        );
                    }
                }

                break;
            }
            case MessageType::JoinServer: {
                auto name = read_join_server(buffer, n);

                std::cout << std::format("'{}' has size {}\n", name, name.size());

                auto [it, inserted] = player_map.try_emplace(sender, name);

                std::string reply;

                if (inserted) {
                    std::string reply = std::format("Welcome, {}", name);
                    
                    sendto(
                        fd,
                        reply.data(),
                        reply.size(),
                        0,
                        reinterpret_cast<sockaddr*>(&sender),
                        sizeof(sender)
                    );

                    auto notification = joined_server_notification(name);

                    for (const auto& [addr, _] : player_map) {
                        if (SockAddrMapper{}(sender, addr)) continue;

                        sendto(
                            fd,
                            notification.data(),
                            notification.size(),
                            0,
                            reinterpret_cast<const sockaddr*>(&addr),
                            sizeof(addr)
                        );
                    }
                }

                break;
            }
            default:
                break;
        }
    }

    return 0;
}