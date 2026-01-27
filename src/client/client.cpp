#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <stdexcept>

int main() {

        int socket_domain = AF_UNIX;
        int socket_type = SOCK_STREAM;
        int socket_protocol = 0; // This is the default

        int socket_fd = socket(socket_domain, socket_type, socket_protocol);
        if (socket_fd < 0) {
            throw std::runtime_error("Socket instance could not be created: " + std::string(strerror(errno)));
        }

        int server_id = 3;
        struct sockaddr_un client_addr;
        std::string SOCK_PATH = std::format("/tmp/socket_id_{}.sock", server_id);

        client_addr.sun_family = socket_domain;
        std::strncpy(client_addr.sun_path, SOCK_PATH.c_str(), sizeof(client_addr.sun_path) -1);
        client_addr.sun_path[sizeof(client_addr.sun_path) -1] = '\0';
        client_addr.sun_len = sizeof(client_addr);
        int len = sizeof(client_addr);
        if (connect(socket_fd, (struct sockaddr*)& client_addr, len) == 0) {
            std::cout << "Connection for client is successful" << std::endl;
            std::string message;
            while (true) {
                std::cin >> message;
                write(socket_fd, message.c_str(), sizeof(message));
            }

        } else {
            std::cout << "Failed" << std::endl;
        }
        
    }