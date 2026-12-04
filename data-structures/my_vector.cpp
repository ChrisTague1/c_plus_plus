#include <iostream>
#include <memory>
#include <format>
#include <stdexcept>

class MyLoudInt {
public:
    MyLoudInt(int data): data_(data) {
        std::cout << "Constructed " << data_ << "\n";
    }

    ~MyLoudInt() {
        std::cout << "Destroyed " << data_ << "\n";
    }
    MyLoudInt(const MyLoudInt& other) {
        data_ = other.data_;
        std::cout << "Copied " << data_ << "\n";
    }
    MyLoudInt(MyLoudInt&& other) noexcept {
        data_ = other.data_;
        std::cout << "Moved " << data_ << "\n";
    }
    MyLoudInt& operator=(const MyLoudInt& other) {
        data_ = other.data_;
        std::cout << "Copy assignment " << data_ << "\n";
        return *this;
    }
    MyLoudInt& operator=(MyLoudInt&& other) noexcept {
        data_ = other.data_;
        std::cout << "Move assignment " << data_ << "\n";
        return *this;
    }

    int operator=(int data) {
        data_ = data;
        return data_;
    }

    int get() const {
        return data_;
    }
private:
    int data_ = 0;
};

template <>
struct std::formatter<MyLoudInt> : std::formatter<int> {
    auto format(const MyLoudInt& x, std::format_context& ctx) const {
        return std::formatter<int>::format(x.get(), ctx);
    }
};

template <typename T>
class MyVector {
public:
    MyVector() = default;
    ~MyVector() {
        std::destroy(data_, data_ + size_);
        if (data_) {
            alloc_.deallocate(data_, capacity_);
        }
    }
    MyVector(const MyVector&) = delete;
    MyVector& operator=(const MyVector&) = delete;

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            size_t new_cap = capacity_ == 0 ? 1 : capacity_ * 2;

            T* data2 = alloc_.allocate(new_cap);
            std::construct_at(data2 + size_, std::forward<Args>(args)...);
            std::uninitialized_move(data_, data_ + size_, data2);
            std::destroy(data_, data_ + size_);

            if (data_) {
                alloc_.deallocate(data_, capacity_);
            }
            data_ = data2;
            capacity_ = new_cap;
        } else {
            std::construct_at(data_ + size_, std::forward<Args>(args)...);
        }
        ++size_;

        return data_[size_ - 1];
    }

    void push_back(const T& item) {
        emplace_back(item);
    }

    void push_back(T&& item) {
        emplace_back(std::move(item));
    }

    void reserve(size_t new_cap) {
        if (new_cap < size_) {
            throw std::runtime_error(std::format("what are you doing, {} is less than {}", new_cap, size_));
        }

        T* data2 = alloc_.allocate(new_cap);
        std::uninitialized_move(data_, data_ + size_, data2);
        std::destroy(data_, data_ + size_);

        if (data_) {
            alloc_.deallocate(data_, capacity_);
        }

        data_ = data2;
        capacity_ = new_cap;
    }

    T& operator[](size_t i) {
        return data_[i];
    }

    size_t size() const {
        return size_;
    }
private:
    std::allocator<T> alloc_;
    T* data_ = nullptr;
    size_t capacity_ = 0;
    size_t size_ = 0;
};

int main() {
    MyVector<MyLoudInt> vec;

    for (int i = 0; i < 5; i++) {
        vec.push_back(i);
    }

    for (int i = 0; i < 5; i++) {
        std::cout << std::format("vec[i] = {}\n", vec[i]);
    }

    return 0;
}