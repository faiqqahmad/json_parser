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

int setup() {

    try {
        // Create the socket instance
        int socket_domain = AF_UNIX;
        int socket_type = SOCK_STREAM;
        int socket_protocol = 0; // This is the default

        int socket_fd = socket(socket_domain, socket_type, socket_protocol);
        if (socket_fd < 0) {
            throw std::runtime_error("Socket instance could not be created: " + std::string(strerror(errno)));
        }

        std::cout << "Created socket instance: " << socket_fd << std::endl;
        // Bind the socket instance to a port, setup address struct, then fill in bind function
        sockaddr_un address;

        address.sun_len = sizeof(address);
        address.sun_family = socket_domain;
        std::string SOCK_PATH = std::format("/tmp/socket_id_{}.sock", socket_fd);
        std::strncpy(address.sun_path, SOCK_PATH.c_str(), sizeof(address.sun_path) - 1);
        address.sun_path[sizeof(address.sun_path) - 1] = '\0';
        
        socklen_t address_len = socklen_t(sizeof(address));

        unlink(SOCK_PATH.c_str()); 
        int bind_value = bind(socket_fd, (struct sockaddr*)&address, address_len);
        if (bind_value != 0) {
            throw std::runtime_error("Socket instance could not be bound to a port: " + std::string(strerror(errno)));
        }

        int backlog_limit = 5;
        int listen_val = listen(socket_fd, backlog_limit);

        if (listen_val != 0) {
            throw std::runtime_error(std::format("Listing on socket {} failed: ", socket_fd, std::string(strerror(errno))));
        }

        std::cout << std::format("Setup for socket id {} is complete!", socket_fd) << std::endl;
        return socket_fd;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return -1;
}

int acceptClient(int socket_fd) {
    sockaddr_un client_addr{};
    socklen_t client_size = sizeof(client_addr);
    struct sockaddr new_client;
    socklen_t new_client_len = sizeof(new_client);
    return accept(socket_fd, (struct sockaddr*)&new_client, &new_client_len);
}


int main() {
    int socket_fd = setup();
    if (socket_fd < 0) return 1;

    std::vector<int> client_ids;

    while (true) {
        fd_set read_vals;
        FD_ZERO(&read_vals);
        FD_SET(socket_fd, &read_vals);
        int max_val = socket_fd;
        for (int cfd : client_ids) {
            FD_SET(cfd, &read_vals);
            if (cfd > max_val) max_val = cfd;
        }
        int ready = select(max_val + 1, &read_vals, NULL, NULL, NULL);
        if (ready < 0) {
            perror("select");
            break;
        }

        if (FD_ISSET(socket_fd, &read_vals)) {
            int client_fd = acceptClient(socket_fd);
            if (client_fd >= 0) {
                client_ids.push_back(client_fd);
                std::cout << "New client: " << client_fd << std::endl;
            } else {
                perror("accept");
            }
        }

        for (auto it = client_ids.begin(); it != client_ids.end(); ) {
            int cfd = *it;

            if (!FD_ISSET(cfd, &read_vals)) {
                it++;
                continue;
            }

            char output[1024];
            ssize_t n = read(cfd, output, sizeof(output) - 1);
            if (n <= 0) {
                // disconnected or error
                close(cfd);
                it = client_ids.erase(it);
            } else {
                output[n] = '\0';
                std::cout << "Client " << cfd << ": " << output << std::endl;
                ++it;
            }
        }
    }

    close(socket_fd);
    return 0;
}
