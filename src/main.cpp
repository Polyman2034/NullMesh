
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <csignal>
#include <limits>

// Platform-specific socket headers
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>

    using Socket = SOCKET;

    #define INVALID_SOCKET_VALUE INVALID_SOCKET
    #define SOCKET_ERROR_VALUE SOCKET_ERROR

#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <cerrno>

    using Socket = int;

    #define INVALID_SOCKET_VALUE -1
    #define SOCKET_ERROR_VALUE -1
#endif

// --------------------------------------------------
// Configuration
// --------------------------------------------------

constexpr int PORT = 8080;
constexpr std::size_t MAX_HEADER_SIZE = 16 * 1024;
constexpr std::size_t MAX_BODY_SIZE = 1024 * 1024;

volatile std::sig_atomic_t serverRunning = 1;

// --------------------------------------------------
// Signal handling
// --------------------------------------------------

void handleShutdown(int signal)
{
    (void)signal;
    serverRunning = 0;
}

// --------------------------------------------------
// Platform-specific socket utilities
// --------------------------------------------------

int getSocketError()
{
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}

void closeSocket(Socket socket)
{
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

bool isInterrupted()
{
#ifdef _WIN32
    return getSocketError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}

// --------------------------------------------------
// Wait until a socket is readable
// --------------------------------------------------

bool waitForReadable(Socket socket, int timeoutSeconds)
{
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(socket, &readSet);

    timeval timeout{};
    timeout.tv_sec = timeoutSeconds;
    timeout.tv_usec = 0;

#ifdef _WIN32
    int result = select(0, &readSet, nullptr, nullptr, &timeout);
#else
    int result = select(socket + 1, &readSet, nullptr, nullptr, &timeout);
#endif

    return result > 0;
}

// --------------------------------------------------
// Send all response bytes
// --------------------------------------------------

bool sendAll(Socket socket, const std::string& data)
{
    std::size_t totalSent = 0;

    while (totalSent < data.size())
    {
#ifdef _WIN32
        int sent = send(
            socket,
            data.data() + totalSent,
            static_cast<int>(data.size() - totalSent),
            0
        );
#else
        ssize_t sent = send(
            socket,
            data.data() + totalSent,
            data.size() - totalSent,
            MSG_NOSIGNAL
        );
#endif

        if (sent == SOCKET_ERROR_VALUE)
        {
            if (isInterrupted())
                continue;

            return false;
        }

        if (sent == 0)
            return false;

        totalSent += static_cast<std::size_t>(sent);
    }

    return true;
}

// --------------------------------------------------
// String utilities
// --------------------------------------------------

std::string toLower(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        }
    );

    return value;
}

std::string trim(const std::string& value)
{
    const std::size_t start = value.find_first_not_of(" \t");

    if (start == std::string::npos)
        return "";

    const std::size_t end = value.find_last_not_of(" \t");

    return value.substr(start, end - start + 1);
}

// --------------------------------------------------
// HTTP Request structure
// --------------------------------------------------

struct HttpRequest
{
    std::string method;
    std::string path;
    std::string version;

    std::vector<std::pair<std::string, std::string>> headers;

    std::string body;

    std::string getHeader(const std::string& name) const
    {
        const std::string target = toLower(name);

        for (const auto& header : headers)
        {
            if (toLower(header.first) == target)
                return header.second;
        }

        return "";
    }
};

// --------------------------------------------------
// HTTP Response structure
// --------------------------------------------------

struct HttpResponse
{
    int statusCode = 200;
    std::string statusText = "OK";
    std::string contentType = "text/plain; charset=utf-8";
    std::string body;
};

// --------------------------------------------------
// HTTP status text
// --------------------------------------------------

std::string getStatusText(int statusCode)
{
    switch (statusCode)
    {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Content Too Large";
        case 431: return "Request Header Fields Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 505: return "HTTP Version Not Supported";

        default: return "Unknown";
    }
}

// --------------------------------------------------
// HTTP response generation
// --------------------------------------------------

std::string generateResponse(const HttpResponse& response)
{
    std::ostringstream output;

    output << "HTTP/1.1 "
           << response.statusCode << " "
           << response.statusText << "\r\n";

    output << "Content-Type: "
           << response.contentType << "\r\n";

    output << "Content-Length: "
           << response.body.size() << "\r\n";

    output << "Connection: close\r\n";

    output << "\r\n";

    output << response.body;

    return output.str();
}

// --------------------------------------------------
// HTTP request parser
// --------------------------------------------------

bool parseRequest(
    const std::string& rawRequest,
    HttpRequest& request,
    int& errorCode
)
{
    errorCode = 400;

    const std::size_t headerEnd = rawRequest.find("\r\n\r\n");

    if (headerEnd == std::string::npos)
        return false;

    if (headerEnd + 4 > MAX_HEADER_SIZE)
    {
        errorCode = 431;
        return false;
    }

    std::istringstream stream(
        rawRequest.substr(0, headerEnd)
    );

    std::string requestLine;

    if (!std::getline(stream, requestLine))
        return false;

    if (!requestLine.empty() && requestLine.back() == '\r')
        requestLine.pop_back();

    std::istringstream requestLineStream(requestLine);

    std::string extra;

    if (!(requestLineStream
        >> request.method
        >> request.path
        >> request.version))
    {
        return false;
    }

    if (requestLineStream >> extra)
        return false;

    // Validate HTTP version
    if (request.version != "HTTP/1.1" &&
        request.version != "HTTP/1.0")
    {
        errorCode = 505;
        return false;
    }

    // Parse headers
    std::string line;

    while (std::getline(stream, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty())
            continue;

        // Reject obsolete folded headers and malformed fields.
        if (line.front() == ' ' || line.front() == '\t')
            return false;

        const std::size_t colon = line.find(':');

        if (colon == std::string::npos || colon == 0)
            return false;

        std::string name = trim(line.substr(0, colon));
        std::string value = trim(line.substr(colon + 1));

        for (unsigned char c : name)
        {
            if (!(std::isalnum(c) ||
                  c == '!' || c == '#' || c == '$' ||
                  c == '%' || c == '&' || c == '\'' ||
                  c == '*' || c == '+' || c == '-' ||
                  c == '.' || c == '^' || c == '_' ||
                  c == '`' || c == '|' || c == '~'))
            {
                return false;
            }
        }

        if (name.empty())
            return false;

        request.headers.emplace_back(name, value);
    }

    if (request.version == "HTTP/1.1" &&
        request.getHeader("Host").empty())
    {
        return false;
    }

    // Transfer-Encoding is not implemented in this version.
    if (!request.getHeader("Transfer-Encoding").empty())
    {
        errorCode = 501;
        return false;
    }

    // Validate Content-Length
    std::string contentLength = request.getHeader("Content-Length");

    if (!contentLength.empty())
    {
        std::size_t length = 0;

        for (unsigned char c : contentLength)
        {
            if (!std::isdigit(c))
                return false;

            const std::size_t digit = c - '0';

            if (length >
                (std::numeric_limits<std::size_t>::max() - digit) / 10)
            {
                return false;
            }

            length = length * 10 + digit;
        }

        if (length > MAX_BODY_SIZE)
        {
            errorCode = 413;
            return false;
        }

        const std::size_t bodyStart = headerEnd + 4;

        if (rawRequest.size() - bodyStart < length)
            return false;

        request.body = rawRequest.substr(bodyStart, length);
    }

    // Remove query parameters from the route path.
    const std::size_t queryPosition = request.path.find('?');

    if (queryPosition != std::string::npos)
        request.path = request.path.substr(0, queryPosition);

    return true;
}

// --------------------------------------------------
// Receive a complete HTTP request
// --------------------------------------------------

bool receiveRequest(
    Socket clientSocket,
    std::string& rawRequest,
    int& errorCode
)
{
    char buffer[4096];

    rawRequest.clear();
    errorCode = 400;

    std::size_t expectedBodySize = 0;
    bool headersParsed = false;

    while (serverRunning)
    {
        if (!waitForReadable(clientSocket, 1))
            continue;

        int received = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (received == SOCKET_ERROR_VALUE)
        {
            if (isInterrupted())
                continue;

            return false;
        }

        if (received == 0)
        {
            // Client disconnected before the request was complete.
            return false;
        }

        rawRequest.append(buffer, received);

        if (!headersParsed)
        {
            const std::size_t headerEnd =
                rawRequest.find("\r\n\r\n");

            if (headerEnd == std::string::npos)
            {
                if (rawRequest.size() > MAX_HEADER_SIZE)
                {
                    errorCode = 431;
                    return false;
                }

                continue;
            }

            if (headerEnd + 4 > MAX_HEADER_SIZE)
            {
                errorCode = 431;
                return false;
            }

            // Find Content-Length from the received headers.
            std::string headerText =
                rawRequest.substr(0, headerEnd);

            std::istringstream headerStream(headerText);

            std::string line;
            std::getline(headerStream, line);

            bool contentLengthFound = false;

            while (std::getline(headerStream, line))
            {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();

                const std::size_t colon = line.find(':');

                if (colon == std::string::npos)
                {
                    errorCode = 400;
                    return false;
                }

                std::string name =
                    toLower(trim(line.substr(0, colon)));

                std::string value =
                    trim(line.substr(colon + 1));

                if (name == "transfer-encoding")
                {
                    errorCode = 501;
                    return false;
                }

                if (name == "content-length")
                {
                    if (contentLengthFound)
                    {
                        errorCode = 400;
                        return false;
                    }

                    contentLengthFound = true;

                    if (value.empty())
                    {
                        errorCode = 400;
                        return false;
                    }

                    for (unsigned char c : value)
                    {
                        if (!std::isdigit(c))
                        {
                            errorCode = 400;
                            return false;
                        }

                        const std::size_t digit = c - '0';

                        if (expectedBodySize >
                            (std::numeric_limits<std::size_t>::max()
                             - digit) / 10)
                        {
                            errorCode = 400;
                            return false;
                        }

                        expectedBodySize =
                            expectedBodySize * 10 + digit;
                    }
                }
            }

            if (expectedBodySize > MAX_BODY_SIZE)
            {
                errorCode = 413;
                return false;
            }

            headersParsed = true;
        }

        const std::size_t headerEnd =
            rawRequest.find("\r\n\r\n");

        const std::size_t bodyStart = headerEnd + 4;

        if (headersParsed &&
            rawRequest.size() - bodyStart >= expectedBodySize)
        {
            return true;
        }
    }

    return false;
}

// --------------------------------------------------
// Process HTTP requests
// --------------------------------------------------

HttpResponse handleRequest(const HttpRequest& request)
{
    HttpResponse response;

    // GET /
    if (request.method == "GET" && request.path == "/")
    {
        response.contentType = "text/html; charset=utf-8";

        response.body =
            "<!DOCTYPE html>"
            "<html>"
            "<head>"
            "<title>NullMesh HTTP Server</title>"
            "</head>"
            "<body>"
            "<h1>Hello from NullMesh!</h1>"
            "<p>Your HTTP server is working.</p>"
            "<p>Built with C++ and TCP sockets.</p>"
            "<a href=\"/hello\">Visit /hello</a>"
            "</body>"
            "</html>";

        return response;
    }

    // GET /hello
    if (request.method == "GET" && request.path == "/hello")
    {
        response.body = "Hello from NullMesh HTTP Server!";
        return response;
    }

    // POST /echo
    if (request.method == "POST" && request.path == "/echo")
    {
        response.statusCode = 200;
        response.statusText = "OK";

        response.contentType = "text/plain; charset=utf-8";

        response.body = request.body;

        return response;
    }

    // POST /submit
    if (request.method == "POST" && request.path == "/submit")
    {
        response.statusCode = 201;
        response.statusText = "Created";

        response.contentType = "text/plain; charset=utf-8";

        response.body =
            "Data received successfully!\n\n"
            "Submitted body:\n" + request.body;

        return response;
    }

    // Unsupported method
    if (request.method != "GET" && request.method != "POST")
    {
        response.statusCode = 405;
        response.statusText = "Method Not Allowed";

        response.contentType = "text/plain; charset=utf-8";

        response.body = "405 - Method Not Allowed";

        return response;
    }

    // Unknown route
    response.statusCode = 404;
    response.statusText = "Not Found";

    response.contentType = "text/plain; charset=utf-8";

    response.body = "404 - Resource Not Found";

    return response;
}

// --------------------------------------------------
// Send HTTP error response
// --------------------------------------------------

void sendErrorResponse(Socket clientSocket, int statusCode)
{
    HttpResponse response;

    response.statusCode = statusCode;
    response.statusText = getStatusText(statusCode);

    response.body =
        std::to_string(statusCode) + " - " +
        response.statusText;

    sendAll(clientSocket, generateResponse(response));
}

// --------------------------------------------------
// Handle one client
// --------------------------------------------------

void handleClient(Socket clientSocket)
{
    std::cout << "\nClient connected!\n";

    std::string rawRequest;
    int errorCode = 400;

    if (!receiveRequest(clientSocket, rawRequest, errorCode))
    {
        if (serverRunning)
        {
            std::cout << "Request reception failed.\n";

            sendErrorResponse(clientSocket, errorCode);
        }

        closeSocket(clientSocket);

        std::cout << "Client connection closed.\n";

        return;
    }

    HttpRequest request;

    if (!parseRequest(rawRequest, request, errorCode))
    {
        std::cout << "Invalid HTTP request.\n";

        sendErrorResponse(clientSocket, errorCode);

        closeSocket(clientSocket);

        return;
    }

    std::cout << "\n----- HTTP REQUEST -----\n";

    std::cout << "Method: " << request.method << "\n";
    std::cout << "Path: " << request.path << "\n";
    std::cout << "Version: " << request.version << "\n";

    std::cout << "Headers:\n";

    for (const auto& header : request.headers)
    {
        std::cout << header.first
                  << ": "
                  << header.second
                  << "\n";
    }

    if (!request.body.empty())
    {
        std::cout << "\nRequest body:\n";
        std::cout << request.body << "\n";
    }

    std::cout << "------------------------\n";

    HttpResponse response = handleRequest(request);

    std::string rawResponse = generateResponse(response);

    if (sendAll(clientSocket, rawResponse))
    {
        std::cout << "HTTP response sent successfully!\n";
        std::cout << "Status: "
                  << response.statusCode
                  << " "
                  << response.statusText
                  << "\n";
    }
    else
    {
        std::cout << "Failed to send HTTP response.\n";
    }

    closeSocket(clientSocket);

    std::cout << "Client disconnected.\n";
}

// --------------------------------------------------
// Main server
// --------------------------------------------------

int main()
{
    std::signal(SIGINT, handleShutdown);

#ifdef _WIN32

    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cerr << "Winsock initialization failed!\n";
        return 1;
    }

    std::cout << "Winsock initialized successfully!\n";

#endif

    Socket serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET_VALUE)
    {
        std::cerr << "Socket creation failed!\n";

#ifdef _WIN32
        WSACleanup();
#endif

        return 1;
    }

    std::cout << "TCP socket created successfully!\n";

    int reuse = 1;

#ifdef _WIN32
    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        reinterpret_cast<const char*>(&reuse),
        sizeof(reuse)
    );
#else
    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &reuse,
        sizeof(reuse)
    );
#endif

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    ) == SOCKET_ERROR_VALUE)
    {
        std::cerr << "Binding failed! Error: "
                  << getSocketError()
                  << "\n";

        closeSocket(serverSocket);

#ifdef _WIN32
        WSACleanup();
#endif

        return 1;
    }

    std::cout << "Socket bound to port "
              << PORT << "!\n";

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR_VALUE)
    {
        std::cerr << "Listen failed!\n";

        closeSocket(serverSocket);

#ifdef _WIN32
        WSACleanup();
#endif

        return 1;
    }

    std::cout << "\n=================================\n";
    std::cout << "       NullMesh HTTP Server      \n";
    std::cout << "=================================\n";

    std::cout << "Server listening on port "
              << PORT << "\n";

    std::cout << "Open: http://localhost:"
              << PORT << "\n";

    std::cout << "Press Ctrl+C to stop the server.\n";

    // Sequential client handling
    while (serverRunning)
    {
        if (!waitForReadable(serverSocket, 1))
            continue;

        if (!serverRunning)
            break;

        sockaddr_in clientAddress{};

#ifdef _WIN32
        int clientLength = sizeof(clientAddress);
#else
        socklen_t clientLength = sizeof(clientAddress);
#endif

        Socket clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientLength
        );

        if (clientSocket == INVALID_SOCKET_VALUE)
        {
            if (!serverRunning)
                break;

            if (isInterrupted())
                continue;

            std::cerr << "Accept failed! Error: "
                      << getSocketError()
                      << "\n";

            continue;
        }

        handleClient(clientSocket);
    }

    closeSocket(serverSocket);

#ifdef _WIN32
    WSACleanup();
#endif

    std::cout << "\nNullMesh HTTP Server stopped.\n";

    return 0;
}
