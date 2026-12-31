
#include <iostream>
#include <cstring>
#include <string>
#include <csignal>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>

    using Socket = SOCKET;

    #define INVALID_SOCKET_VALUE INVALID_SOCKET
    #define SOCKET_ERROR_VALUE SOCKET_ERROR

    int getSocketError()
    {
        return WSAGetLastError();
    }

    void closeSocket(Socket socket)
    {
        closesocket(socket);
    }

#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <sys/select.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <cerrno>

    using Socket = int;

    #define INVALID_SOCKET_VALUE (-1)
    #define SOCKET_ERROR_VALUE (-1)

    int getSocketError()
    {
        return errno;
    }

    void closeSocket(Socket socket)
    {
        close(socket);
    }

#endif

// Controls whether the server should continue running.
volatile std::sig_atomic_t serverRunning = 1;

// Handles Ctrl + C.
void handleShutdown(int signal)
{
    (void)signal;
    serverRunning = 0;
}

// Wait until a socket becomes readable or the timeout expires.
// Returns:
//  1 = socket is ready
//  0 = timeout
// -1 = error
int waitForReadable(Socket socket, int timeoutSeconds)
{
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(socket, &readSet);

    timeval timeout{};
    timeout.tv_sec = timeoutSeconds;
    timeout.tv_usec = 0;

#ifdef _WIN32
    int result = select(
        0,
        &readSet,
        nullptr,
        nullptr,
        &timeout
    );
#else
    int result = select(
        socket + 1,
        &readSet,
        nullptr,
        nullptr,
        &timeout
    );
#endif

    return result;
}

// Send all bytes, even if send() transmits only part of the data.
bool sendAll(Socket socket, const char* data, size_t length)
{
    size_t totalSent = 0;

    while (totalSent < length)
    {
#ifdef _WIN32
        int bytesSent = send(
            socket,
            data + totalSent,
            static_cast<int>(length - totalSent),
            0
        );
#else
        auto bytesSent = send(
            socket,
            data + totalSent,
            length - totalSent,
            MSG_NOSIGNAL
        );
#endif

        if (bytesSent == SOCKET_ERROR_VALUE)
        {
#ifdef _WIN32
            if (getSocketError() == WSAEINTR)
                continue;
#else
            if (errno == EINTR)
                continue;
#endif
            return false;
        }

        if (bytesSent == 0)
            return false;

        totalSent += static_cast<size_t>(bytesSent);
    }

    return true;
}

int main()
{
    // Step 1: Register Ctrl + C handler.
    std::signal(SIGINT, handleShutdown);

    // Step 2: Initialize Winsock on Windows.
#ifdef _WIN32
    WSADATA wsaData;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        std::cout << "Winsock initialization failed: "
                  << result << '\n';
        return 1;
    }

    std::cout << "Winsock initialized successfully!\n";
#endif

    // Step 3: Create TCP socket.
    Socket serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET_VALUE)
    {
        std::cout << "Socket creation failed: "
                  << getSocketError() << '\n';

#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "TCP socket created successfully!\n";

    // Step 4: Configure server address.
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Step 5: Bind socket to port 8080.
    if (bind(
            serverSocket,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) == SOCKET_ERROR_VALUE)
    {
        std::cout << "Bind failed: "
                  << getSocketError() << '\n';

        closeSocket(serverSocket);

#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "Socket bound to port 8080!\n";

    // Step 6: Start listening for connections.
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR_VALUE)
    {
        std::cout << "Listen failed: "
                  << getSocketError() << '\n';

        closeSocket(serverSocket);

#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "Server is listening on port 8080!\n";

    // Step 7: Continuously accept clients.
    while (serverRunning)
    {
        // Wait for a connection, checking shutdown every second.
        int ready = waitForReadable(serverSocket, 1);

        if (!serverRunning)
            break;

        if (ready == 0)
            continue;

        if (ready == SOCKET_ERROR_VALUE)
        {
#ifdef _WIN32
            if (getSocketError() == WSAEINTR)
                continue;
#else
            if (errno == EINTR)
                continue;
#endif

            std::cout << "Select failed: "
                      << getSocketError() << '\n';
            break;
        }

        sockaddr_in clientAddress{};

#ifdef _WIN32
        int clientAddressSize = sizeof(clientAddress);
#else
        socklen_t clientAddressSize = sizeof(clientAddress);
#endif

        Socket clientSocket = accept(
            serverSocket,
            (sockaddr*)&clientAddress,
            &clientAddressSize
        );

        if (clientSocket == INVALID_SOCKET_VALUE)
        {
            if (!serverRunning)
                break;

            std::cout << "Accept failed: "
                      << getSocketError() << '\n';
            continue;
        }

        std::cout << "\nClient connected successfully!\n";

        // Step 8: Handle multiple messages from this client.
        char buffer[1024];
        std::string pendingData;

        bool closeClient = false;

        while (serverRunning && !closeClient)
        {
            // Wait for incoming data, checking shutdown every second.
            int clientReady = waitForReadable(clientSocket, 1);

            if (!serverRunning)
                break;

            if (clientReady == 0)
                continue;

            if (clientReady == SOCKET_ERROR_VALUE)
            {
#ifdef _WIN32
                if (getSocketError() == WSAEINTR)
                    continue;
#else
                if (errno == EINTR)
                    continue;
#endif

                std::cout << "Socket wait failed: "
                          << getSocketError() << '\n';
                break;
            }

            auto bytesReceived = recv(
                clientSocket,
                buffer,
                sizeof(buffer),
                0
            );

            // Client disconnected gracefully.
            if (bytesReceived == 0)
            {
                std::cout << "Client disconnected gracefully.\n";
                break;
            }

            // Receive error.
            if (bytesReceived == SOCKET_ERROR_VALUE)
            {
#ifdef _WIN32
                if (getSocketError() == WSAEINTR)
                    continue;
#else
                if (errno == EINTR)
                    continue;
#endif

                std::cout << "Receive failed: "
                          << getSocketError() << '\n';
                break;
            }

            // Accumulate received TCP data.
            pendingData.append(
                buffer,
                static_cast<size_t>(bytesReceived)
            );

            // Step 9: Extract complete newline-delimited messages.
            size_t newlinePosition;
            bool messageTooLarge = false;

            while ((newlinePosition = pendingData.find('\n'))
                   != std::string::npos)
            {
                if (newlinePosition > 4096)
                {
                    std::cout << "Message too large. Closing client.\n";
                    messageTooLarge = true;
                    break;
                }

                std::string message =
                    pendingData.substr(0, newlinePosition);

                pendingData.erase(0, newlinePosition + 1);

                // Remove carriage return for CRLF messages.
                if (!message.empty() && message.back() == '\r')
                {
                    message.pop_back();
                }

                std::cout << "Client says: "
                          << message << '\n';

                // Step 10: Send response.
                const char* response =
                    "Message received by NullMesh!\n";

                if (!sendAll(
                        clientSocket,
                        response,
                        strlen(response)
                    ))
                {
                    std::cout << "Send failed: "
                              << getSocketError() << '\n';

                    closeClient = true;
                    break;
                }

                std::cout << "Response sent successfully!\n";
            }

            // Close client if a complete message exceeds the limit.
            if (messageTooLarge)
            {
                closeClient = true;
                break;
            }

            // Step 11: Prevent unlimited incomplete message growth.
            if (pendingData.size() > 4096)
            {
                std::cout << "Message too large. Closing client.\n";
                closeClient = true;
                break;
            }
        }

        // Step 12: Close client and return to accept().
        closeSocket(clientSocket);

        std::cout << "Client connection closed.\n";
    }

    // Step 13: Graceful server shutdown.
    std::cout << "\nShutting down NullMesh...\n";

    closeSocket(serverSocket);

#ifdef _WIN32
    WSACleanup();
#endif

    std::cout << "NullMesh stopped successfully.\n";

    return 0;
}
