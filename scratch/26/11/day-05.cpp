#include <iostream>
#include <chrono>
#include <thread>

void worker(std::stop_token stoken, int id) {
    while (!stoken.stop_requested()) {
        std::cout << "Worker " << id << " is getting shit done...\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }

    std::cout << "Worker " << id << " is shutting down\n";
}

int main() {
    std::jthread job(worker, 1);

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    return 0;
}