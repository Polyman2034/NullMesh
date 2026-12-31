# NullMesh — Architecture

## 1. Project Overview

NullMesh is a TCP server built from scratch using C++17 and operating-system socket APIs.

The project aims to understand how network communication works internally and how an application uses the operating system to communicate with other applications.

The server creates a TCP socket, binds it to a local port, listens for incoming connections, accepts a client, receives data, and sends a response.

NullMesh currently supports:

- Windows using Winsock.
- Linux using POSIX sockets.

## 2. System Architecture

NullMesh follows a basic client-server architecture.

```text
+------------------+          +----------------------+
|                  |          |                      |
|      Client      | <------> |    NullMesh Server   |
|                  |   TCP    |                      |
+------------------+          +----------------------+
                                      |
                                      |
                             +-------------------+
                             | Socket API Layer  |
                             +-------------------+
                                      |
                         +------------+------------+
                         |                         |
                         v                         v
                  +-------------+           +-------------+
                  |   Winsock   |           | POSIX       |
                  |   Windows  |           | Linux       |
                  +-------------+           +-------------+
```

### How it works

1. The server initializes its networking environment where required.
2. The server creates a TCP socket.
3. The socket is bound to a local address and port.
4. The server starts listening for connections.
5. A client connects and the server accepts the connection.
6. The server receives client data.
7. The server sends a response.
8. Both sockets are closed and platform-specific resources are cleaned up.

## 3. Main Components

### 3.1 Client

The client is the program that connects to NullMesh.

Its responsibilities are:

- Create a socket.
- Connect to the server.
- Send data.
- Receive responses.
- Close its socket.

A Python socket client is currently used to test communication with the C++ server.

### 3.2 TCP Server

The TCP server is the main application in NullMesh.

Its responsibilities are:

- Create a listening socket.
- Bind the socket to an IP address and port.
- Listen for incoming connections.
- Accept a client connection.
- Receive client data.
- Send a response.
- Close sockets when finished.

### 3.3 Platform Socket APIs

NullMesh uses different socket APIs depending on the operating system.

**Windows — Winsock**

- `WSAStartup()`
- `socket()`
- `bind()`
- `listen()`
- `accept()`
- `recv()`
- `send()`
- `closesocket()`
- `WSACleanup()`

**Linux — POSIX sockets**

- `socket()`
- `bind()`
- `listen()`
- `accept()`
- `recv()`
- `send()`
- `close()`

Linux uses `errno` to report socket errors, while Windows uses `WSAGetLastError()` for Winsock errors.

### 3.4 Operating System

The operating system manages socket resources and performs the underlying network operations.

NullMesh requests these operations through the platform's socket API.

## 4. TCP Server Lifecycle

The current server follows this sequence:

```text
          Windows only
          WSAStartup()
                |
                v
             socket()
                |
                v
              bind()
                |
                v
             listen()
                |
                v
             accept()
                |
                v
              recv()
                |
                v
          Process Data
                |
                v
              send()
                |
                v
       Close Client Socket
                |
                v
      Close Listening Socket
                |
                v
          Windows only
          WSACleanup()
```

### Function Responsibilities

| Function | Responsibility |
|---|---|
| `WSAStartup()` | Initializes Winsock on Windows. |
| `socket()` | Creates a socket. |
| `bind()` | Assigns a local IP address and port. |
| `listen()` | Prepares the socket to accept connections. |
| `accept()` | Accepts a client connection. |
| `recv()` | Receives data from the client. |
| `send()` | Sends data to the client. |
| `closesocket()` | Closes a socket on Windows. |
| `close()` | Closes a socket on Linux. |
| `WSACleanup()` | Cleans up Winsock resources on Windows. |

## 5. Socket Design

NullMesh uses two sockets during client communication.

### Listening Socket

The listening socket waits for incoming client connections.

It is created using `socket()`, assigned an address using `bind()`, and prepared using `listen()`.

### Client Socket

When a client connects, `accept()` returns a new socket.

This socket is used to communicate with that particular client.

```text
              TCP SERVER
                  |
          +-------+-------+
          |               |
          v               |
    Listening Socket      |
          |               |
        accept()           |
          |               |
          v               |
     Client Socket        |
          |               |
       recv()/send()       |
          |               |
          v               |
        Client
```

**Current implementation:** The server accepts one client connection, communicates with it, and then closes both sockets. The listening socket is not yet reused to accept additional clients.

## 6. Address Configuration

NullMesh uses an IPv4 address structure called `sockaddr_in`.

Example:

```cpp
sockaddr_in serverAddress{};

serverAddress.sin_family = AF_INET;
serverAddress.sin_port = htons(8080);
serverAddress.sin_addr.s_addr = INADDR_ANY;
```

The server uses:

- IPv4 as the address family.
- Port `8080` as the listening port.
- `INADDR_ANY` to listen on all available local IPv4 interfaces.

`htons()` converts the port number into network byte order.

## 7. Data Communication

NullMesh uses TCP to exchange data between the client and server.

Communication happens through:

- `recv()` to receive bytes.
- `send()` to send bytes.

TCP provides a continuous stream of bytes. It does not automatically separate data into application messages.

The current implementation performs one receive operation and one send operation. It does not yet handle partial transfers or implement application-level message framing.

## 8. Error Handling

Network operations can fail. NullMesh checks the return values of important socket functions.

### Windows

| Function | Failure indication |
|---|---|
| `WSAStartup()` | Non-zero error code |
| `socket()` | `INVALID_SOCKET` |
| `bind()` | `SOCKET_ERROR` |
| `listen()` | `SOCKET_ERROR` |
| `accept()` | `INVALID_SOCKET` |
| `recv()` | `SOCKET_ERROR` |
| `send()` | `SOCKET_ERROR` |

`WSAGetLastError()` provides the error code for failed Winsock operations.

### Linux

| Function | Failure indication |
|---|---|
| `socket()` | `-1` |
| `bind()` | `-1` |
| `listen()` | `-1` |
| `accept()` | `-1` |
| `recv()` | `-1` |
| `send()` | `-1` |

Linux socket errors are reported through `errno`.

## 9. Resource Management

Sockets use resources managed by the operating system.

NullMesh closes sockets when they are no longer needed.

The cleanup sequence is:

1. Close the connected client socket.
2. Close the listening socket.
3. Call `WSACleanup()` on Windows after Winsock use is finished.

Linux uses `close()` instead of `closesocket()` and does not require `WSACleanup()`.

## 10. Current Architecture Scope

The current architecture focuses on a basic, blocking TCP server.

It covers:

- IPv4 TCP socket creation.
- Cross-platform socket handling.
- Local address and port binding.
- Listening for client connections.
- Accepting one client.
- Receiving and sending data.
- Closing sockets and cleaning up resources.

The implementation has been compiled and tested in GitHub Codespaces on Linux using a Python socket client.

The architecture is intentionally kept simple so the underlying TCP communication process is easy to understand.

Future improvements include multiple-client handling, reliable data transmission, and HTTP request handling.

## 10. Current TCP Server Architecture

The TCP server is the foundation of NullMesh.

It uses operating-system socket APIs to establish connections and exchange data with clients.

The server remains active and handles multiple clients sequentially.

**Current flow:**

```text
Initialize Networking
        |
        v
    Create Socket
        |
        v
       bind()
        |
        v
      listen()
        |
        v
  Accept Client Loop
        |
        v
      accept()
        |
        v
 Receive Client Data
        |
        v
  Process Client Data
        |
        v
    Send Response
        |
        v
  Close Client Socket
        |
        +------> Accept Next Client
```

The listening socket remains open while the server is running.

## 11. Introduction to HTTP

### What is HTTP?

HTTP stands for Hypertext Transfer Protocol.

It defines how a client and server exchange requests and responses.

For example, when a browser opens a webpage:

1. The browser sends an HTTP request.
2. The server receives the request.
3. The server processes it.
4. The server sends an HTTP response.
5. The browser displays the response.

**Important distinction:**

- TCP provides the communication channel.
- HTTP defines the structure and meaning of the messages exchanged through that channel.

NullMesh uses HTTP/1.0 and HTTP/1.1 over TCP.

## 12. TCP vs HTTP

| TCP | HTTP |
|---|---|
| Transport-layer protocol. | Application-layer protocol. |
| Transfers a stream of bytes. | Defines requests and responses. |
| Manages reliable data delivery. | Defines methods, paths, headers and status codes. |
| Does not understand GET or POST. | Uses methods such as GET and POST. |
| Does not define webpage content. | Can carry HTML, text, JSON and other content. |

**Example:**

TCP delivers bytes to NullMesh.

The HTTP parser interprets those bytes as a request such as `GET /hello`.

## 13. HTTP Request Structure

An HTTP request generally contains:

1. Request line.
2. Headers.
3. Blank line.
4. Optional request body.

Example:

```http
POST /echo HTTP/1.1
Host: localhost:8080
Content-Type: text/plain
Content-Length: 14

Hello NullMesh!
```

### Request Line

```text
POST /echo HTTP/1.1
```

It contains:

- **Method:** What action the client wants to perform.
- **Path:** Which resource the client wants.
- **Version:** Which HTTP version is being used.

### Headers

Headers provide additional information about the request.

Examples:

- `Host`: Identifies the requested host.
- `Content-Type`: Describes the body format.
- `Content-Length`: Specifies the body size in bytes.

### Blank Line

The blank line separates the headers from the request body.

HTTP/1.x uses `\r\n` for line endings and `\r\n\r\n` to mark the end of the headers.

### Request Body

The body contains optional data sent by the client.

For example, a POST request can send form data or text.

## 14. HTTP Response Structure

An HTTP response generally contains:

1. Status line.
2. Response headers.
3. Blank line.
4. Optional response body.

Example:

```http
HTTP/1.1 200 OK
Content-Type: text/plain
Content-Length: 17
Connection: close

Hello from NullMesh!
```

### Status Line

```text
HTTP/1.1 200 OK
```

It contains the HTTP version, status code and status description.

### Response Headers

Headers provide information about the response.

Examples:

- `Content-Type`: Describes the response body.
- `Content-Length`: Specifies the response body size.
- `Connection`: Describes the connection handling preference.

### Response Body

The body contains the actual response content, such as HTML or plain text.

## 15. HTTP Methods

HTTP methods describe the action requested by a client.

| Method | Purpose |
|---|---|
| GET | Retrieve a resource. |
| POST | Submit data to the server. |

NullMesh currently supports GET and POST.

## 16. HTTP Status Codes

Status codes tell the client what happened while processing its request.

| Code | Meaning |
|---|---|
| 200 | OK |
| 201 | Created |
| 204 | No Content |
| 400 | Bad Request |
| 404 | Not Found |
| 405 | Method Not Allowed |
| 413 | Content Too Large |
| 431 | Request Header Fields Too Large |
| 500 | Internal Server Error |
| 501 | Not Implemented |
| 505 | HTTP Version Not Supported |

## 17. HTTP Request Parsing

### Why do we need request parsing?

TCP provides bytes, but the server needs to understand what the client is requesting.

The HTTP parser converts the received bytes into meaningful request information.

For example:

```text
POST /echo HTTP/1.1
```

Can be interpreted as:

```text
Method: POST
Path:   /echo
Version: HTTP/1.1
```

The parser also extracts headers and the request body.

### Important parsing considerations

- A request may arrive across multiple `recv()` calls.
- The server must identify the end of the headers.
- The server must determine the request body size.
- The server must handle incomplete and malformed requests.
- The server must enforce request-size limits.

## 18. Content-Length

`Content-Length` specifies the number of bytes in an HTTP request body.

Example:

```http
POST /echo HTTP/1.1
Host: localhost:8080
Content-Length: 5

Hello
```

The server uses this value to determine how many body bytes it needs to receive.

**Current NullMesh implementation:** Request bodies are handled using `Content-Length`. Chunked transfer encoding is not supported.

## 19. NullMesh HTTP Architecture

The HTTP layer is built on top of the existing TCP socket infrastructure.

```text
              HTTP CLIENT
                   |
                   v
             TCP CONNECTION
                   |
                   v
          TCP SOCKET LAYER
                   |
                   v
         HTTP REQUEST RECEIVER
                   |
                   v
           HTTP REQUEST PARSER
                   |
                   v
          REQUEST HANDLER / ROUTER
                   |
                   v
         HTTP RESPONSE GENERATOR
                   |
                   v
             SEND RESPONSE
                   |
                   v
                CLIENT
```

### Component Responsibilities

| Component | Responsibility |
|---|---|
| TCP Socket Layer | Creates connections and transfers bytes. |
| HTTP Request Receiver | Receives the complete HTTP request. |
| HTTP Request Parser | Extracts method, path, version, headers and body. |
| Request Handler / Router | Decides what to do based on the request. |
| HTTP Response Generator | Creates the HTTP status line, headers and body. |
| Response Sender | Sends the response to the client. |

## 20. Current HTTP Routes

| Method | Path | Purpose |
|---|---|---|
| GET | `/` | Displays the homepage. |
| GET | `/hello` | Returns a hello message. |
| POST | `/echo` | Returns the submitted request body. |
| POST | `/submit` | Accepts submitted data and returns 201 Created. |

Unknown routes return `404 Not Found`.

## 21. Current Implementation Scope

The current HTTP server supports:

- HTTP/1.0 and HTTP/1.1 request parsing.
- GET and POST.
- Request-line and header parsing.
- Request bodies using Content-Length.
- HTTP response generation.
- HTTP status codes.
- Basic malformed and oversized request handling.
- Multiple sequential client connections.

Current limitations:

- One HTTP request is handled per connection.
- Connections are closed after the response.
- Clients are handled sequentially.
- Chunked transfer encoding is not supported.
- HTTPS/TLS is not implemented.
- Concurrent client handling is planned for Stage 3.

## 22. Future Architecture

The next development stage will focus on improving the server's ability to handle multiple clients efficiently.

Planned areas include:

- Concurrent client handling.
- Multithreading or event-driven architecture.
- Non-blocking sockets.
- Connection management.
- Thread safety.
- Performance and stress testing.

The architecture will evolve as these features are implemented.
