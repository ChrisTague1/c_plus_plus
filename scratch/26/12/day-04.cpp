#include <iostream>
#include <vector>
#include <utility>
#include <format>

template<typename... Args>
void print(std::format_string<Args...> fmt, Args&&... args) {
    std::cout << std::format(fmt, std::forward<Args>(args)...) << '\n';
}

template <typename T>
class Heap {
public:
    void insert(T&& item) {
        emplace(std::move(item));
    }
    void insert(const T& item) {
        emplace(item);
    }
    
    template <class... Args>
    void emplace(Args&&... args) {
        data.emplace_back(std::forward<Args>(args)...);
        percolate_up(data.size() - 1);
    }

    friend std::ostream& operator<<(std::ostream& os, const Heap& heap) {
        size_t count = 0;
        size_t next_count = 1;
        for (const auto& item : heap.data) {
            os << item << ' ';

            if (++count == next_count) {
                next_count *= 2;
                count = 0;
                os << '\n';
            }
        }

        if (count != 0)
            os << '\n';

        return os;
    }

    T pop() {
        std::swap(data[0], data[data.size() - 1]);
        
        T popped = std::move(data.back());
        data.pop_back();

        if (data.size())
            percolate_down(0);

        return popped;
    }

    T& peek() const {
        return data[0];
    }

    bool empty() const {
        return data.empty();
    }
private:
    std::vector<T> data;

    void percolate_up(size_t i) {
        T me = std::move(data[i]);
        while (i > 0) {
            size_t parent = (i - 1) / 2;

            if (!(me < data[parent])) break;

            data[i] = std::move(data[parent]);
            i = parent;
        }
        data[i] = std::move(me);
    }

    void percolate_down(size_t i) {
        size_t n = data.size() - 1;
        size_t swapping;

        T me = std::move(data[i]);

        for (;;) {
            size_t li = i * 2 + 1;
            size_t ri = i * 2 + 2;

            if (ri <= n) {
                swapping = data[li] < data[ri] ? li : ri;
            } else if (li <= n) {
                swapping = li;
            } else {
                return;
            }

            if (data[i] > data[swapping]) {
                data[i] = std::move(data[swapping]);
                i = swapping;
            } else {
                return;
            }
        }

        data[i] = std::move(me);
    }
};

int main() {
    Heap<int> heap;

    heap.insert(5);
    heap.insert(4);
    heap.insert(3);
    heap.insert(2);

    std::cout << heap << '\n';

    while (!heap.empty()) {
        auto a = heap.pop();
        print("a = {}", a);
    }
    std::cout << '\n';

    return 0;
}