#pragma once

#include <string_view>

template <size_t N>
std::string_view read_join_server(const std::array<std::byte, N>& buffer, ssize_t n) {
    return std::string_view(reinterpret_cast<const char*>(buffer.data() + 1), n - 1);
}
