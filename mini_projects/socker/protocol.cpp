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

}
