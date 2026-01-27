# TCP Chat

A simple C++ chat application using Unix Domain Sockets for local communication.

## Structure

*   `src/server/server.cpp`: The chat server that manages connections and broadcasts messages.
*   `src/client/client.cpp`: The chat client that connects to the server to send and receive messages.

## Building

You can build the server and client using a C++20 compliant compiler (e.g., `clang++` or `g++`).

```bash
# Build the server
clang++ -std=c++20 src/server/server.cpp -o server

# Build the client
clang++ -std=c++20 src/client/client.cpp -o client
```

## Usage

1.  **Start the Server:**

    Run the server first. It will create a Unix domain socket (e.g., `/tmp/socket_id_3.sock`) and listen for connections.

    ```bash
    ./server
    ```

2.  **Start the Client(s):**

    In separate terminal windows, start one or more clients.

    ```bash
    ./client
    ```

    *Note: Ensure the `server_id` in `client.cpp` matches the socket created by the server.*

3.  **Chat:**

    Type messages in the client windows and press Enter. The server will broadcast the messages to all other connected clients.