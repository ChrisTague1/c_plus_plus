#pragma once

#include <string_view>
#include <variant>

namespace socker {
    
constexpr size_t MAX_NAME_LEN = 32;

std::vector<std::byte> join_server(std::string_view name);
template <size_t N> std::string_view read_join_server(const std::array<std::byte, N>& buffer, ssize_t n);

std::vector<std::byte> joined_server_notification(std::string_view name);

struct JoinedServerNotification {
    std::string_view name;
};

using ClientMessage = std::variant<std::monostate, JoinedServerNotification>;

ClientMessage read_client_message(std::vector<std::byte>& bytes);

enum class MessageType : uint8_t {
    JoinServer,
    LeaveServer,
    JoinedServerNotification
};

#include "protocol.ipp"

}
