#include <iostream>
#include <string_view>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

void be_house() {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5000),
        .sin_addr = {
            .s_addr = INADDR_ANY
        }
    };

    bind(fd, (struct sockaddr *) &addr, sizeof(addr));

    while (1) {
        char buffer[2048];

        struct sockaddr_in sender;
        socklen_t sender_len = sizeof(sender);

        ssize_t n = recvfrom(
            fd,
            buffer,
            sizeof(buffer),
            0,
            (struct sockaddr *) &sender,
            &sender_len
        );

        char sender_ip[INET6_ADDRSTRLEN];

        inet_ntop(
            AF_INET,
            &sender.sin_addr,
            sender_ip,
            sizeof(sender_ip)
        );

        std::string_view content(buffer, n);

        std::cout << sender_ip << ":" << ntohs(sender.sin_port) << " -> " << content << "\n";
    }
}

void be_player() {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in dest = {
        .sin_family = AF_INET,
        .sin_port = htons(5000)
    };

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &dest.sin_addr
    );

    const char* message = "hey there";

    sendto(
        fd,
        message,
        strlen(message),
        0,
        (struct sockaddr *) &dest,
        sizeof(dest)
    );
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " [house|player] [host] [port]\n";
        return -1;
    }

    std::string_view option(argv[1]);

    bool house = option == "house";
    bool player = option == "player";

    if (house == player) {
        std::cerr << "Usage: " << argv[0] << " [house|player]\n";
        return -1;
    }

    if (house) {
        be_house();
    } else {
        be_player();
    }

    return 0;
}