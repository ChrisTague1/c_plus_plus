#include <iostream>
#include <string_view>
#include <string>
#include <algorithm>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>
#include <atomic>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <format>

#include "protocol.h"

using namespace socker;

static std::atomic<bool> running(true);

void input_listener(int wakeup) {
    std::string input;

    while (running && std::getline(std::cin, input)) {
        if (input == "q" || input == "Q") {
            running = false;

            char buf = 1;
            write(wakeup, &buf, 1);
            break;
        }
    }
}

struct ConnectionDetails {
    sockaddr_in dest;
    int fd;

    ~ConnectionDetails() {
        close(fd);
    }
};

void leave(const ConnectionDetails& connection) {
    Message message {
        .message_type = MessageType::LeaveServer
    };
    sendto(
        connection.fd,
        &message,
        sizeof(message),
        0,
        reinterpret_cast<const sockaddr*>(&connection.dest),
        sizeof(connection.dest)
    );
}

ConnectionDetails login(std::string_view name) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr {
        .sin_family = AF_INET,
        .sin_port = htons(0),
        .sin_addr = {.s_addr = INADDR_ANY},
    };

    bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    sockaddr_in dest {
        .sin_family = AF_INET,
        .sin_port = htons(5000),
    };

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &dest.sin_addr
    );

    Message message {
        .message_type = MessageType::JoinServer,
    };
    size_t name_size = std::min(name.size(), MAX_NAME_LEN - 1);
    std::copy_n(name.data(), name_size, message.join_server.name);
    message.join_server.name[name_size] = '\0';

    sendto(
        fd,
        &message,
        sizeof(message),
        0,
        reinterpret_cast<sockaddr*>(&dest),
        sizeof(dest)
    );

    return ConnectionDetails {
        .dest = dest,
        .fd = fd
    };
}

class DisplayMessages {
public:
    DisplayMessages(): reader(read) {}

    void write_message(std::string& message) {
        {
            std::lock_guard lock(mtx);

            display_messages.push_back(std::move(message));
        }

        cv.notify_one();
    }
private:
    void read() {
        while (true) {
            std::string message;

            {
                std::unique_lock lock(mtx);

                cv.wait(lock, [this] {
                    return !display_messages.empty();
                });

                message = std::move(display_messages.front());
                display_messages.pop_front();
            }

            std::cout << message << '\n';
        }
    }

    std::deque<std::string> display_messages;
    std::jthread reader;
    std::mutex mtx;
    std::condition_variable cv;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "You gotta give me a name man :(\n";
        return -1;
    }

    DisplayMessages display_messages;

    const ConnectionDetails connection = login(std::string_view(argv[1]));

    int wakeup_fds[2];
    pipe(wakeup_fds);

    int wakeup_read = wakeup_fds[0];
    int wakeup_write = wakeup_fds[1];

    std::jthread listener(input_listener, wakeup_write);

    std::vector<pollfd> fds(2);
    fds[0].fd = connection.fd;
    fds[0].events = POLLIN;
    fds[1].fd = wakeup_read;
    fds[1].events = POLLIN;

    while (running) {
        int ret = poll(fds.data(), fds.size(), -1);

        if (ret < 0) {
            break;
        }

        if (fds[1].revents & POLLIN) {
            leave(connection);
            break;
        }

        if (fds[0].revents & POLLIN) {
            char buffer[256];
            ssize_t n = recv(connection.fd, &buffer, sizeof(buffer), 0);

            display_messages.write_message(std::format("{} bytes from server: {}"));
            std::cout << n << " bytes from server: ";
            std::cout.write(buffer, n);
            std::cout << "\n";
        }
    }

    return 0;
}