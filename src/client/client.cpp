#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <format>
#include <sys/select.h>

int main() {
    int socket_domain = AF_UNIX;
    int socket_type   = SOCK_STREAM;
    int socket_protocol = 0;

    int socket_fd = socket(socket_domain, socket_type, socket_protocol);
    if (socket_fd < 0) {
        throw std::runtime_error("socket() failed: " + std::string(strerror(errno)));
    }

    int server_id = 3; // must match the server path you printed / chose
    sockaddr_un addr{};
    std::string SOCK_PATH = std::format("/tmp/socket_id_{}.sock", server_id);

    addr.sun_family = socket_domain;
    std::strncpy(addr.sun_path, SOCK_PATH.c_str(), sizeof(addr.sun_path) - 1);
    addr.sun_path[sizeof(addr.sun_path) - 1] = '\0';

    // For AF_UNIX, addrlen is typically offsetof + path length
    socklen_t len = static_cast<socklen_t>(
        offsetof(sockaddr_un, sun_path) + std::strlen(addr.sun_path) + 1
    );

    if (connect(socket_fd, reinterpret_cast<sockaddr*>(&addr), len) != 0) {
        std::cerr << "connect() failed: " << strerror(errno) << "\n";
        close(socket_fd);
        return 1;
    }

    std::cout << "Connected! Type messages and press Enter.\n";

    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(socket_fd, &readfds);
        FD_SET(STDIN_FILENO, &readfds);

        int max_fd = (socket_fd > STDIN_FILENO) ? socket_fd : STDIN_FILENO;

        int ready = select(max_fd + 1, &readfds, nullptr, nullptr, nullptr);
        if (ready < 0) {
            perror("select");
            break;
        }

        // 1) Incoming message from server
        if (FD_ISSET(socket_fd, &readfds)) {
            char buf[1024];
            ssize_t n = recv(socket_fd, buf, sizeof(buf) - 1, 0);
            if (n == 0) {
                std::cout << "\nServer closed the connection.\n";
                break;
            }
            if (n < 0) {
                std::cerr << "\nrecv() error: " << strerror(errno) << "\n";
                break;
            }
            buf[n] = '\0';
            std::cout << buf << std::flush;
        }

        // 2) User typed something
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            std::string line;
            if (!std::getline(std::cin, line)) {
                // stdin closed (Ctrl-D)
                break;
            }
            line.push_back('\n'); // newline helps message display / framing

            ssize_t sent = send(socket_fd, line.c_str(), line.size(), 0);
            if (sent < 0) {
                std::cerr << "send() failed: " << strerror(errno) << "\n";
                break;
            }
        }
    }

    close(socket_fd);
    return 0;
}
