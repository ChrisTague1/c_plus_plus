#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <span>

constexpr int64_t DATA_SIZE = 1024 * 1024 * 1024;

struct PacketMetadata {
    size_t size;
    int64_t n;

    static constexpr size_t get_offset() {
        return (sizeof(PacketMetadata) + 63) / 64 * 64;
    }

    std::span<const std::byte> get_packet() const {
        const auto* bytes = reinterpret_cast<const std::byte*>(this);
        return std::span<const std::byte>(bytes + get_offset(), n);
    }
};

int main() {
    std::unique_ptr<std::byte[]> data = std::make_unique_for_overwrite<std::byte[]>(DATA_SIZE);

    return 0;
}