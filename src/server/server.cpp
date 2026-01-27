#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <format>
#include <vector>
#include <sys/select.h>

static std::string makeSockPath(int socket_fd) {
    return std::format("/tmp/socket_id_{}.sock", socket_fd);
}

int setup(std::string& sock_path_out) {
    // Create the socket instance
    int socket_domain = AF_UNIX;
    int socket_type = SOCK_STREAM;
    int socket_protocol = 0;

    int socket_fd = socket(socket_domain, socket_type, socket_protocol);
    if (socket_fd < 0) {
        throw std::runtime_error("socket() failed: " + std::string(strerror(errno)));
    }

    std::cout << "Created socket instance: " << socket_fd << std::endl;

    // Bind
    sockaddr_un address{};
    address.sun_family = socket_domain;

    sock_path_out = makeSockPath(socket_fd);
    if (sock_path_out.size() >= sizeof(address.sun_path)) {
        throw std::runtime_error("Socket path too long for sockaddr_un.sun_path");
    }

    std::strncpy(address.sun_path, sock_path_out.c_str(), sizeof(address.sun_path) - 1);
    address.sun_path[sizeof(address.sun_path) - 1] = '\0';

    // Remove stale socket file if it exists
    unlink(sock_path_out.c_str());

    // For AF_UNIX, addrlen is typically offsetof + path length
    socklen_t address_len = static_cast<socklen_t>(
        offsetof(sockaddr_un, sun_path) + std::strlen(address.sun_path) + 1
    );

    if (bind(socket_fd, reinterpret_cast<sockaddr*>(&address), address_len) != 0) {
        throw std::runtime_error("bind() failed: " + std::string(strerror(errno)));
    }

    // Listen
    int backlog_limit = 16;
    if (listen(socket_fd, backlog_limit) != 0) {
        throw std::runtime_error("listen() failed: " + std::string(strerror(errno)));
    }

    std::cout << std::format("Server listening on {}\n", sock_path_out);
    return socket_fd;
}

int acceptClient(int socket_fd) {
    return accept(socket_fd, nullptr, nullptr);
}

static void broadcastToOthers(const std::vector<int>& client_ids,
                              int sender_fd,
                              const char* data,
                              size_t len) {
    for (int out_fd : client_ids) {
        if (out_fd == sender_fd) continue;

        // Minimal: assume send writes everything (usually ok for tiny messages locally)
        // For production, you must loop until all bytes are sent or handle EWOULDBLOCK.
        ssize_t sent = send(out_fd, data, len, 0);
        if (sent < 0) {
            // Don't drop the whole server on a send error; just log it.
            std::cerr << "send() to client " << out_fd
                      << " failed: " << strerror(errno) << "\n";
        }
    }
}

int main() {
    try {
        std::string sock_path;
        int listen_fd = setup(sock_path);

        std::vector<int> client_ids;

        while (true) {
            fd_set read_vals;
            FD_ZERO(&read_vals);

            FD_SET(listen_fd, &read_vals);
            int max_fd = listen_fd;

            for (int cfd : client_ids) {
                FD_SET(cfd, &read_vals);
                if (cfd > max_fd) max_fd = cfd;
            }

            int ready = select(max_fd + 1, &read_vals, nullptr, nullptr, nullptr);
            if (ready < 0) {
                perror("select");
                break;
            }

            // New connection pending?
            if (FD_ISSET(listen_fd, &read_vals)) {
                int client_fd = acceptClient(listen_fd);
                if (client_fd >= 0) {
                    client_ids.push_back(client_fd);
                    std::cout << "New client connected: " << client_fd << "\n";
                } else {
                    perror("accept");
                }
            }

            // Handle readable clients
            for (auto it = client_ids.begin(); it != client_ids.end(); ) {
                int cfd = *it;

                if (!FD_ISSET(cfd, &read_vals)) {
                    ++it;
                    continue;
                }

                char buf[1024];
                ssize_t n = recv(cfd, buf, sizeof(buf), 0);

                if (n == 0) {
                    // Client disconnected
                    std::cout << "Client disconnected: " << cfd << "\n";
                    close(cfd);
                    it = client_ids.erase(it);
                    continue;
                }

                if (n < 0) {
                    std::cerr << "recv() error on client " << cfd
                              << ": " << strerror(errno) << "\n";
                    close(cfd);
                    it = client_ids.erase(it);
                    continue;
                }

                // Optional: log on server
                std::cout << "From " << cfd << ": " << std::string(buf, buf + n);

                // Broadcast to everyone else
                broadcastToOthers(client_ids, cfd, buf, static_cast<size_t>(n));

                ++it;
            }
        }

        // Cleanup
        for (int cfd : client_ids) close(cfd);
        close(listen_fd);
        unlink(sock_path.c_str());
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
}
