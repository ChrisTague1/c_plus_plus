#pragma once

namespace socker {
    
constexpr size_t MAX_NAME_LEN = 32;

std::vector<std::byte> join_server(std::string_view name);

template <size_t N>
std::string_view read_join_server(const std::array<std::byte, N>& buffer, ssize_t n) {
    return std::string_view(reinterpret_cast<const char*>(buffer.data() + 1), n - 1);
}

enum class MessageType : uint8_t {
    JoinServer,
    LeaveServer,
    CreateRoom,
};

#pragma pack(push, 1)
struct Message {
    MessageType message_type;
    union {
        struct {
            char name[MAX_NAME_LEN];
        } join_server;
    };
};

}

#pragma pack(pop)
