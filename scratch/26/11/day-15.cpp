#include <iostream>
#include <string_view>
#include <string>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

void activate_sender() {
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

void activate_receiver() {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5000),
        .sin_addr = {
            .s_addr = INADDR_ANY
        },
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

        char sender_ip[INET_ADDRSTRLEN];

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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Must pass either sender or receiver arg, got nothing\n";
        return -1;
    }

    std::string_view second(argv[1]);

    bool sender = second == "sender";
    bool receiver = second == "receiver";

    if (sender == receiver) {
        std::cerr << "Must pass either sender or receiver, not whatever you sent\n";
        return -1;
    }

    if (sender) {
        activate_sender();
    } else {
        activate_receiver();
    }

    return 0;
}