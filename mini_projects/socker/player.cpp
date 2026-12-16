#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <format>
#include <iostream>
#include <mutex>
#include <ranges>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

#include "protocol.h"

using namespace socker;

template <typename... Args>
static void print(std::format_string<Args...> fmt, Args&&... args) {
    std::cout << std::format(fmt, std::forward<Args>(args)...);
}

class DisplayMessages {
public:
    DisplayMessages() : reader([this](std::stop_token st) { read(st); }) {}

    void write_message(std::string&& message) { emplace(std::move(message)); }

    void write_message(const std::string& message) { emplace(message); }

    template <class... Args>
    void emplace(Args&&... args) {
        {
            std::lock_guard lock(mtx);

            display_messages.emplace_back(std::forward<Args>(args)...);
        }

        cv.notify_one();
    }

    template <typename... Args>
    void write(std::format_string<Args...> fmt, Args&&... args) {
        emplace(std::format(fmt, std::forward<Args>(args)...));
    }

private:
    void read(std::stop_token st) {
        while (true) {
            std::string message;

            {
                std::unique_lock lock(mtx);

                const auto res = cv.wait(
                    lock, st, [this] { return !display_messages.empty(); });

                if (!res) return;

                message = std::move(display_messages.front());
                display_messages.pop_front();
            }

            std::cout << message << '\n';
        }
    }

    std::deque<std::string> display_messages;
    std::mutex mtx;
    std::condition_variable_any cv;
    std::jthread reader;
};

class ConnectionDetails {
public:
    ConnectionDetails(std::string_view name) {
        int fd = socket(AF_INET, SOCK_DGRAM, 0);

        sockaddr_in addr{
            .sin_family = AF_INET,
            .sin_port = htons(0),
            .sin_addr = {.s_addr = INADDR_ANY},
        };

        bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

        sockaddr_in dest{
            .sin_family = AF_INET,
            .sin_port = htons(5000),
        };

        inet_pton(AF_INET, "127.0.0.1", &dest.sin_addr);

        auto message = join_server(name);

        sendto(fd, message.data(), message.size(), 0,
               reinterpret_cast<sockaddr*>(&dest), sizeof(dest));

        this->dest = dest;
        this->fd = fd;
    }
    ConnectionDetails(const ConnectionDetails&) = delete;
    ConnectionDetails(ConnectionDetails&&) = delete;
    ConnectionDetails& operator=(const ConnectionDetails&) = delete;
    ConnectionDetails& operator=(ConnectionDetails&&) = delete;
    ~ConnectionDetails() {
        auto leave_message = static_cast<std::byte>(MessageType::LeaveServer);
        sendto(fd, &leave_message, sizeof(leave_message), 0,
               reinterpret_cast<const sockaddr*>(&dest), sizeof(dest));
        close(fd);
    }

    sockaddr_in dest;
    int fd;
};

struct UserInput {
    std::string data;
};

struct NetworkInput {
    std::vector<std::byte> data;
};

struct UserKilled {};

using RawInput = std::variant<UserInput, NetworkInput, UserKilled>;

class TheInputGetter {
public:
    TheInputGetter(const ConnectionDetails& connection) {
        // assumed that this object will only be consumed by a single thread
        int finished_fds[2];
        pipe(finished_fds);

        finished_read = finished_fds[0];
        finished_write = finished_fds[1];

        listener_thread =
            std::jthread([this, &connection] { input_loop(connection); });
    }
    TheInputGetter(const TheInputGetter&) = delete;
    TheInputGetter(TheInputGetter&&) = delete;
    TheInputGetter& operator=(const TheInputGetter&) = delete;
    TheInputGetter& operator=(TheInputGetter&&) = delete;
    ~TheInputGetter() {
        char buf = 1;
        write(finished_write, &buf, sizeof(buf));

        if (listener_thread.joinable()) {
            listener_thread.join();
        }

        close(finished_read);
        close(finished_write);
    }
    bool empty() {
        std::lock_guard lk(mtx);
        return queue.empty();
    }
    RawInput get_input() {
        std::unique_lock lk(mtx);
        cv.wait(lk, [this] { return !queue.empty(); });
        auto item = std::move(queue.front());
        queue.pop_front();
        return item;
    }

private:
    void input_loop(const ConnectionDetails& connection) {
        std::array<pollfd, 3> polls{
            pollfd{STDIN_FILENO, POLLIN, 0},
            pollfd{connection.fd, POLLIN, 0},
            pollfd{finished_read, POLLIN, 0},
        };

        char buffer[4096];

        while (true) {
            int result = poll(polls.data(), polls.size(), -1);

            if (result < 0) {
                if (errno == EINTR) continue;
                break;
            }

            if (polls[2].revents & POLLIN) {
                break;
            }

            if (!(polls[0].revents & POLLIN) && !(polls[1].revents & POLLIN)) {
                continue;
            }

            std::vector<RawInput> items;
            items.reserve(2);

            if (polls[0].revents & POLLIN) {
                ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));

                if (n > 0) {
                    items.emplace_back(UserInput{std::string(buffer, n)});
                } else if (n == 0) {
                    {
                        std::unique_lock lk(mtx);
                        queue.emplace_back(UserKilled{});
                    }
                    cv.notify_one();
                    break;
                }
            }

            if (polls[1].revents & POLLIN) {
                ssize_t n = recv(connection.fd, buffer, sizeof(buffer), 0);

                if (n > 0) {
                    std::vector<std::byte> data;
                    data.resize(n);
                    std::memcpy(data.data(), buffer, n);
                    items.emplace_back(NetworkInput{std::move(data)});
                }
            }

            {
                std::unique_lock lk(mtx);

                for (size_t i = 0; i < items.size(); ++i) {
                    queue.emplace_back(std::move(items[i]));
                }
            }

            if (!items.empty()) {
                cv.notify_one();
            }
        }
    }

    std::deque<RawInput> queue;
    std::condition_variable cv;
    std::mutex mtx;
    std::jthread listener_thread;
    int finished_read;
    int finished_write;
};

template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};

template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

struct HomePage {
    bool view_joins = true;
    bool printed_joins = false;
};

using GameState = std::variant<HomePage>;

inline constexpr std::string_view home_message = R"(-------------------------------------------
J = View player joined server notifications
-------------------------------------------)";

class TheInputParser {
public:
    TheInputParser(const ConnectionDetails& connection, DisplayMessages* display_messages) :
        input_getter(connection),
        display_messages(display_messages),
        game_state(HomePage{})
    {
        display_messages->write(home_message);

        while (running) {
            auto input = input_getter.get_input();

            std::visit(Overloaded{
                [this](UserInput& user_input) {
                    parse_user_event(user_input);
                },
                [this](NetworkInput& network_input) {
                    parse_network_event(network_input);
                },
                [this](UserKilled&) {
                    running = false;
                }
            }, input);
        }
    }
private:
    void parse_user_event(UserInput& user_input) {
        for (auto line : std::views::split(user_input.data, '\n')) {
            std::string_view view(line.begin(), line.end());

            if (view == "q" || view == "Q") {
                running = false;
                break;
            } else if ((view == "j" || view == "J") && std::holds_alternative<HomePage>(game_state)) {
                auto& state = std::get<HomePage>(game_state);

                if (state.view_joins && state.printed_joins) {
                    display_messages->write(home_message);
                }

                state.view_joins = !state.view_joins;
                state.printed_joins = false;
            }
        }
    }
    void parse_network_event(NetworkInput& network_input) {
        auto client_message = read_client_message(network_input.data);

        std::visit(Overloaded{
            [this](JoinedServerNotification& joined_server_notification) {
                if (std::holds_alternative<HomePage>(game_state)) {
                    auto& state = std::get<HomePage>(game_state);

                    if (state.view_joins) {
                        display_messages->write("{} joined the server", joined_server_notification.name);
                        state.printed_joins = true;
                    }
                }
            },
            [](std::monostate _) {/* Invalid message */}
        }, client_message);
    }
    TheInputGetter input_getter;
    DisplayMessages* display_messages;
    GameState game_state;
    bool running = true;
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "You gotta give me a name man :(\n";
        return -1;
    }

    DisplayMessages display_messages;
    const ConnectionDetails connection(argv[1]);

    TheInputParser parser(connection, &display_messages);

    return 0;
}