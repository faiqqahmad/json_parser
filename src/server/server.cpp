#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <stdexcept>
#include <format>


int main() {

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
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "Finished!" << std::endl;
    std::cout << __cplusplus << std::endl;

    return 0;
}