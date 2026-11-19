#include <iostream>
#include <array>
#include <optional>

template <typename T, size_t N>
class RingBuffer {
    struct Cell {
        T data;
        bool read = true;
        bool wrote = false;

        Cell() = default;
        Cell(T data_): data(std::move(data_)), read(false), wrote(true) {}
    };

    std::array<Cell, N> buffer;
    size_t reader = 0;
    size_t writer = 0;
public:
    void push(T data) {
        if (!buffer[writer].read || buffer[writer].wrote) return;

        buffer[writer++] = Cell(std::move(data));

        if (writer == N) writer = 0;
    }

    std::optional<T> pop() {
        if (!buffer[reader].wrote) return std::nullopt;

        auto out = buffer[reader].data;

        buffer[reader].read = true;
        buffer[reader++].wrote = false;

        if (reader == N) reader = 0;

        return out;
    }

    friend std::ostream& operator<<(std::ostream& os, const RingBuffer& ring_buffer) {
        for (size_t i = 0; i < N; ++i) {
            os << (ring_buffer.buffer[i].read ? 'R' : 'X') << ' ';
        }
        os << '\n';

        for (size_t i = 0; i < N; ++i) {
            os << (ring_buffer.buffer[i].wrote ? 'W' : 'X') << ' ';
        }
        os << '\n';

        for (size_t i = 0; i < N; ++i) {
            char out = ' ';

            if (i == ring_buffer.reader) out = 'r';

            os << out << ' ';
        }
        os << '\n';

        for (size_t i = 0; i < N; ++i) {
            char out = ' ';

            if (i == ring_buffer.writer) out = 'w';

            os << out << ' ';
        }
        os << '\n';

        return os;
    }
};

int main() {
    // push, pop, front, back, peek, at, size, capacity, empty, full, clear, resize, begin, end

    RingBuffer<int, 10> buffer;

    std::cout << buffer;

    for (int i = 0; i < 12; ++i) {
        buffer.push(i);
    }

    std::cout << buffer;

    for (int i = 0; i < 20; ++i) {
        auto out = buffer.pop();

        std::cout << "read " << (out.has_value() ? out.value() : -1) << "\n";
    }

    std::cout << buffer;

    return 0;
}