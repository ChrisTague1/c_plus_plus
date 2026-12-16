#include <iostream>
#include <cstddef>
#include <memory>
#include <string_view>
#include <cstring>
#include <array>
#include <cstddef>
#include <vector>

#include "protocol.h"

namespace socker {

std::vector<std::byte> join_server(std::string_view name) {
    std::vector<std::byte> data(1 + name.size());
    data[0] = static_cast<std::byte>(MessageType::JoinServer);
    std::memcpy(data.data() + 1, name.data(), name.size());

    return data;
}

std::vector<std::byte> joined_server_notification(std::string_view name) {
    std::vector<std::byte> data(1 + name.size());
    data[0] = static_cast<std::byte>(MessageType::JoinedServerNotification);
    std::memcpy(data.data() + 1, name.data(), name.size());

    return data;
}

std::string_view read_joined_server_notification(std::vector<std::byte>& bytes) {
    return std::string_view(reinterpret_cast<const char*>(bytes.data() + 1), bytes.size() - 1);
}

ClientMessage read_client_message(std::vector<std::byte>& bytes) {
    auto message_type = static_cast<MessageType>(bytes[0]);

    switch (message_type) {
        case MessageType::JoinedServerNotification: {
            return JoinedServerNotification {
                .name = std::string_view(reinterpret_cast<const char*>(bytes.data() + 1), bytes.size() - 1)
            };
        }
        default:
            return std::monostate{};
    }
}

}
