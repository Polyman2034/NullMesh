# NullMesh — Architecture

## 1. Project Overview

NullMesh is a TCP/HTTP server built from scratch using C++17 and operating-system socket APIs.

The project aims to understand how network communication works internally and how an application uses the operating system to communicate with other applications.

It begins with a foundational TCP server and builds an HTTP server on top of the TCP communication layer.

The TCP server creates a socket, binds it to a local port, listens for incoming connections, accepts clients, receives data, and sends responses.

The HTTP layer processes incoming TCP data as HTTP requests, extracts request information, handles routes, and generates HTTP responses.

NullMesh currently supports:

- Windows using Winsock.
- Linux using POSIX sockets.
- TCP client-server communication.
- Persistent TCP server operation.
- Multiple clients handled sequentially.
- HTTP/1.0 and HTTP/1.1 request parsing.
- HTTP GET and POST methods.
- Basic HTTP routing and response generation.

The project is developed in stages to understand the networking concepts before introducing more advanced server architecture.

---

## 2. System Architecture

NullMesh follows a client-server architecture.

The architecture consists of three main layers:

1. Client layer.
2. TCP communication layer.
3. HTTP application layer.

The TCP layer handles network communication, while the HTTP layer interprets the data exchanged through that connection.

```text
             +----------------------+
             |                      |
             |        Client        |
             |                      |
             +----------+-----------+
                        |
                        | TCP Connection
                        |
             +----------v-----------+
             |                      |
             |   NullMesh Server    |
             |                      |
             +----------+-----------+
                        |
             +----------v-----------+
             |                      |
             |   HTTP Application   |
             |                      |
             | Request Parsing      |
             | Routing              |
             | Response Generation  |
             |                      |
             +----------+-----------+
                        |
             +----------v-----------+
             |                      |
             |   TCP Socket Layer   |
             |                      |
             | Create Socket        |
             | Bind                 |
             | Listen               |
             | Accept               |
             | Receive / Send       |
             |                      |
             +----------+-----------+
                        |
             +----------v-----------+
             |   Operating System   |
             +----------+-----------+
                        |
              +---------+---------+
              |                   |
              v                   v
        +-----------+       +-----------+
        |  Winsock  |       |   POSIX   |
        |  Windows  |       |   Linux   |
        +-----------+       +-----------+
```

### How it works

1. The server initializes its networking environment where required.
2. The server creates a TCP listening socket.
3. The socket is bound to a local address and port.
4. The server starts listening for incoming connections.
5. The server waits for a client connection.
6. When a client connects, the server accepts the connection.
7. The server receives data from the connected client.
8. The application processes the received data.
9. The server sends a response.
10. The connected client socket is closed when the client session is complete.
11. The listening socket remains active so that another client can connect.

For HTTP communication, the application additionally parses the request, identifies the requested route, generates an HTTP response, and sends it through the TCP connection.

---

## 3. Main Components

### 3.1 Client

The client is the program that connects to NullMesh.

Its responsibilities include:

- Create or obtain a socket.
- Connect to the server.
- Send data.
- Receive responses.
- Close its socket.

Different clients are used to test NullMesh:

- Python socket clients for raw TCP communication.
- Web browsers for HTTP GET requests.
- Python HTTP requests for testing GET and POST functionality.

The client is separate from the NullMesh server implementation.

### 3.2 TCP Server

The TCP server is the foundation of NullMesh.

Its responsibilities include:

- Initialize the networking environment where required.
- Create a listening socket.
- Bind the socket to an IP address and port.
- Listen for incoming connections.
- Accept client connections.
- Receive client data.
- Process incoming messages.
- Send responses reliably.
- Handle client disconnections.
- Close client sockets after handling them.
- Continue accepting subsequent clients.

The server uses a persistent listening loop and handles clients sequentially.

### 3.3 HTTP Application Layer

The HTTP application layer is built on top of the TCP server.

Its responsibilities include:

- Receive HTTP request data.
- Parse the request line.
- Extract the HTTP method, path, and version.
- Parse request headers.
- Determine the request body length.
- Receive the complete request body.
- Identify the requested route.
- Process GET and POST requests.
- Generate HTTP status lines and response headers.
- Generate response bodies.
- Send the HTTP response.

This layer allows the TCP server to understand application-level HTTP communication instead of treating all incoming data as arbitrary bytes.

### 3.4 Platform Socket APIs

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

### 3.5 Operating System

The operating system manages socket resources and performs the underlying network operations.

NullMesh requests these operations through the platform's socket API.

The operating system is responsible for the lower-level networking functionality, while NullMesh controls how the application uses the socket interface.

---

## 4. TCP Server Lifecycle

The current TCP server follows a persistent lifecycle.

Unlike the original implementation, which handled one client and terminated, the current design continues running and accepts subsequent clients.

### Current lifecycle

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
      Accept Client Loop
              |
              v
           accept()
              |
              v
      Receive Client Data
              |
              v
       Process Messages
              |
              v
        Send Response
              |
              v
      Close Client Socket
              |
              |
              +--------> Accept Next Client
              |
              v
       Server Shutdown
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
| `accept()` | Accepts a client connection and returns a connected socket. |
| `recv()` | Receives data from the client. |
| `send()` | Sends data to the client. |
| `closesocket()` | Closes a socket on Windows. |
| `close()` | Closes a socket on Linux. |
| `WSACleanup()` | Cleans up Winsock resources on Windows. |

### Important distinction

The listening socket and client socket have different responsibilities.

- The listening socket remains open while the server is running.
- The client socket is used for communication with one connected client.
- After a client session finishes, its socket is closed.
- The server returns to the accept loop to wait for another client.

The current implementation handles clients sequentially, not concurrently.

---

## 5. Socket Design

NullMesh uses two types of sockets during client communication.

### 5.1 Listening Socket

The listening socket waits for incoming client connections.

It is created using `socket()`, assigned a local address using `bind()`, and prepared to accept connections using `listen()`.

The listening socket remains open throughout normal server operation.

### 5.2 Client Socket

When a client connects, `accept()` returns a new connected socket.

This socket is used to communicate with that particular client.

It is separate from the listening socket.

```text
                TCP SERVER
                    |
                    |
             Listening Socket
                    |
                 listen()
                    |
                    v
                 accept()
                    |
                    v
              Client Socket
                    |
             +------+------+
             |             |
             v             v
           recv()        send()
             |             |
             +------+------+
                    |
                    v
              Client Session
                    |
                    v
          Close Client Socket
                    |
                    v
          Return to accept()
```

### Current implementation

- One listening socket is maintained.
- The server accepts one client at a time.
- Each connected client is handled separately.
- After the client session finishes, the connected socket is closed.
- The listening socket is reused to accept the next client.

**Important:** Sequential client handling does not mean the server terminates after each client. The server remains active while accepting and handling subsequent connections.

---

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

### Why network byte order?

Different computer architectures may store multi-byte values differently.

Network protocols use a standard byte order called network byte order, which is big-endian.

Functions such as `htons()` convert values from host byte order to network byte order.

---

## 7. TCP Data Communication

NullMesh uses TCP to exchange data between clients and the server.

Communication happens through:

- `recv()` to receive bytes.
- `send()` to send bytes.

### 7.1 TCP as a Byte Stream

TCP provides a reliable, ordered stream of bytes.

However, TCP does not automatically separate application data into individual messages.

For example, if a client sends:

```text
Message 1
Message 2
```

The receiving application is not guaranteed to receive these as two separate messages.

A single `recv()` call may return:

- Part of a message.
- One complete message.
- Multiple messages together.

The application must implement its own message-framing mechanism when message boundaries matter.

### 7.2 Newline-Based Message Framing

The TCP server uses newline-based message framing.

A newline character (`\n`) indicates the end of an application-level message.

Example:

```text
Hello NullMesh!
Second message
Third message
```

The server identifies complete messages using the newline delimiter.

This is an application-level convention built on top of TCP.

### 7.3 Reliable Sending

A call to `send()` may transmit fewer bytes than requested.

Therefore, the application must handle partial sends.

NullMesh uses a `sendAll()` approach to continue sending until all intended bytes have been accepted by the local socket API or an error occurs.

### 7.4 Receiving Multiple Messages

The server continues receiving data from the connected client instead of assuming that one `recv()` call contains the entire communication.

It processes complete messages according to the implemented framing mechanism.

### Important distinction

A successful `send()` means the local operating system accepted bytes for transmission. It does not prove that the remote application received or processed them.

---

## 8. Error Handling

Network operations can fail. NullMesh checks the return values of important socket functions.

### 8.1 Windows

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

### 8.2 Linux

| Function | Failure indication |
|---|---|
| `socket()` | `-1` |
| `bind()` | `-1` |
| `listen()` | `-1` |
| `accept()` | `-1` |
| `recv()` | `-1` |
| `send()` | `-1` |

Linux socket errors are reported through `errno`.

### 8.3 Connection Handling

The server also needs to distinguish between different receive outcomes:

- A positive return value indicates that bytes were received.
- A return value of zero indicates that the peer has closed its sending direction.
- An error indication means the receive operation failed.

These outcomes must be handled appropriately so that a client disconnection does not unnecessarily terminate the entire server.

---

## 9. Resource Management

Sockets use resources managed by the operating system.

NullMesh closes sockets when they are no longer needed.

### Client Cleanup

After a client session finishes:

1. Close the connected client socket.
2. Return to the listening loop.
3. Wait for the next client connection.

### Server Cleanup

When the server shuts down:

1. Stop accepting new connections.
2. Close the listening socket.
3. Call `WSACleanup()` on Windows after Winsock use is finished.

Linux uses `close()` instead of `closesocket()` and does not require `WSACleanup()`.

### Important distinction

Closing a client socket does not mean that the entire server has stopped.

The listening socket remains active until the server itself shuts down.

---

## 10. Current TCP Server Architecture

The TCP server is the foundation of NullMesh.

It uses operating-system socket APIs to establish connections and exchange data with clients.

The server remains active and handles multiple clients sequentially.

### Current flow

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
  Identify Complete Messages
        |
        v
  Process Client Messages
        |
        v
    Send Response
        |
        v
  Close Client Socket
        |
        +------> Accept Next Client
```

### Current TCP Capabilities

- IPv4 TCP socket creation.
- Cross-platform socket handling.
- Local address and port binding.
- Listening for incoming connections.
- Persistent server operation.
- Multiple messages from a client.
- Multiple clients handled sequentially.
- Newline-based message framing.
- Handling partial sends.
- Client disconnection handling.
- Basic error handling.
- Socket cleanup.

### Current TCP Limitations

- Clients are handled sequentially.
- Concurrent client handling is not implemented.
- The server uses blocking socket operations.
- The application-level message framing is newline-based.

These limitations define the current TCP stage and provide a foundation for more advanced networking features.

---

## 11. Introduction to HTTP

### What is HTTP?

HTTP stands for Hypertext Transfer Protocol.

It defines how a client and server exchange requests and responses.

For example, when a browser opens a webpage:

1. The browser sends an HTTP request.
2. The server receives the request.
3. The server processes it.
4. The server sends an HTTP response.
5. The browser interprets and displays the response.

### Important distinction

- TCP provides the communication channel.
- HTTP defines the structure and meaning of the messages exchanged through that channel.

NullMesh uses HTTP/1.0 and HTTP/1.1 over TCP.

---

## 12. TCP vs HTTP

| TCP | HTTP |
|---|---|
| Transport-layer protocol. | Application-layer protocol. |
| Transfers a stream of bytes. | Defines requests and responses. |
| Provides reliable, ordered byte-stream delivery. | Defines methods, paths, headers and status codes. |
| Does not understand GET or POST. | Uses methods such as GET and POST. |
| Does not define webpage content. | Can carry HTML, text, JSON and other content. |
| Does not provide application-level message boundaries. | Defines the structure of HTTP messages. |

### Example

TCP delivers bytes to NullMesh.

The HTTP parser interprets those bytes as a request such as:

```http
GET /hello HTTP/1.1
Host: localhost:8080
```

TCP handles the communication channel, while the HTTP layer interprets the request.

---

## 13. HTTP Request Structure

An HTTP/1.x request generally contains:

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

### 13.1 Request Line

```text
POST /echo HTTP/1.1
```

It contains:

- **Method:** What action the client wants to perform.
- **Path:** Which resource the client wants.
- **Version:** Which HTTP version is being used.

### 13.2 Headers

Headers provide additional information about the request.

Examples:

- `Host`: Identifies the requested host.
- `Content-Type`: Describes the body format.
- `Content-Length`: Specifies the body size in bytes.

### 13.3 Blank Line

The blank line separates the headers from the request body.

HTTP/1.x uses `\r\n` for line endings and `\r\n\r\n` to mark the end of the headers.

### 13.4 Request Body

The body contains optional data sent by the client.

For example, a POST request can send form data or text.

The request body is interpreted according to the request headers and the server's supported request-body handling.

---

## 14. HTTP Response Structure

An HTTP/1.x response generally contains:

1. Status line.
2. Response headers.
3. Blank line.
4. Optional response body.

Example:

```http
HTTP/1.1 200 OK
Content-Type: text/plain
Content-Length: 20
Connection: close

Hello from NullMesh!
```

### 14.1 Status Line

```text
HTTP/1.1 200 OK
```

It contains:

- HTTP version.
- Status code.
- Reason phrase.

### 14.2 Response Headers

Headers provide information about the response.

Examples:

- `Content-Type`: Describes the response body.
- `Content-Length`: Specifies the response body size in bytes.
- `Connection`: Describes connection handling.

### 14.3 Blank Line

The blank line separates the response headers from the response body.

### 14.4 Response Body

The body contains the actual response content, such as HTML or plain text.

### Current NullMesh Behavior

The HTTP server generates a response and closes the client connection after sending it.

It does not currently implement persistent HTTP connections.

---

## 15. HTTP Methods

HTTP methods describe the action requested by a client.

| Method | Purpose |
|---|---|
| GET | Retrieve a resource. |
| POST | Submit data to the server. |

NullMesh currently supports GET and POST.

### GET

GET is used to retrieve a resource or information from the server.

Example:

```http
GET /hello HTTP/1.1
Host: localhost:8080
```

### POST

POST is used to submit data to the server.

Example:

```http
POST /echo HTTP/1.1
Host: localhost:8080
Content-Type: text/plain
Content-Length: 14

Hello NullMesh!
```

The server reads the submitted body and processes it according to the requested route.

---

## 16. HTTP Status Codes

Status codes tell the client what happened while processing its request.

### Common HTTP Status Codes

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

These are common HTTP status codes, not a claim that every code is implemented by NullMesh.

### Status Codes Used by NullMesh

The current implementation includes responses for successful requests, unknown routes, and certain invalid or unsupported requests.

Examples include:

- `200 OK` for successful requests.
- `201 Created` for the implemented submit route.
- `404 Not Found` for unknown routes.
- `501 Not Implemented` for unsupported Transfer-Encoding.

Other error responses should be documented according to the actual implementation and test results.

---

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
Path: /echo
Version: HTTP/1.1
```

The parser also extracts headers and the request body.

### Main Parsing Responsibilities

1. Identify the end of the request headers.
2. Extract the request line.
3. Identify the HTTP method.
4. Extract the requested path.
5. Identify the HTTP version.
6. Parse the request headers.
7. Determine the request body length.
8. Receive the complete request body.
9. Validate the request before processing it.

### Important Parsing Considerations

- A request may arrive across multiple `recv()` calls.
- The server must identify the end of the headers.
- The server must determine the request body size.
- The server must handle incomplete and malformed requests.
- The server must enforce request-size limits.
- The server must not assume that one TCP read contains one complete HTTP request.

---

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

### Why is it important?

TCP is a byte stream. The body may arrive in multiple reads.

For example, a body containing 100 bytes might arrive in several `recv()` operations.

The server must continue receiving until the declared body length has arrived or an error or disconnection prevents completion.

### Current NullMesh Implementation

- Request bodies are handled using `Content-Length`.
- The server receives the body according to the declared length.
- Request-size limits are applied.
- Chunked Transfer-Encoding is not supported.

---

## 19. NullMesh HTTP Architecture

The HTTP layer is built on top of the existing TCP socket infrastructure.

The TCP layer handles the connection and transfers bytes, while the HTTP layer interprets those bytes as structured requests and responses.

### Architecture Flow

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
            RESPONSE SENDER
                   |
                   v
          CLOSE CLIENT CONNECTION
                   |
                   v
                 CLIENT
```

### Component Responsibilities

| Component | Responsibility |
|---|---|
| TCP Socket Layer | Creates connections and transfers bytes. |
| HTTP Request Receiver | Receives the HTTP request data. |
| HTTP Request Parser | Extracts method, path, version, headers and body. |
| Request Handler / Router | Decides what to do based on the request. |
| HTTP Response Generator | Creates the HTTP status line, headers and body. |
| Response Sender | Sends the response to the client. |

### HTTP Request Processing

1. A client establishes a TCP connection.
2. The server accepts the connection.
3. The HTTP request data is received.
4. The request line and headers are parsed.
5. The body is received according to Content-Length when present.
6. The request is validated.
7. The router identifies the requested endpoint.
8. The appropriate handler processes the request.
9. An HTTP response is generated.
10. The response is sent to the client.
11. The connection is closed.

---

## 20. Current HTTP Routes

NullMesh currently supports the following routes:

| Method | Path | Purpose |
|---|---|---|
| GET | `/` | Displays the homepage. |
| GET | `/hello` | Returns a hello message. |
| POST | `/echo` | Returns the submitted request body. |
| POST | `/submit` | Accepts submitted data and returns 201 Created. |

### Unknown Routes

If the requested route does not exist, the server returns:

```http
HTTP/1.1 404 Not Found
```

The route handler connects the HTTP request path and method to the corresponding server functionality.

---

## 21. Current Implementation Scope

The current NullMesh architecture covers both TCP communication and HTTP request processing.

### TCP Capabilities

- IPv4 TCP socket creation.
- Windows Winsock support.
- Linux POSIX socket support.
- Local address and port binding.
- Listening for incoming connections.
- Persistent server operation.
- Multiple messages from one client.
- Multiple clients handled sequentially.
- Newline-based message framing.
- Reliable full-send handling through `sendAll()`.
- Client disconnection handling.
- Basic error handling.
- Socket resource cleanup.

### HTTP Capabilities

- HTTP/1.0 and HTTP/1.1 request parsing.
- GET and POST methods.
- Request-line parsing.
- Header parsing.
- HTTP/1.1 Host header validation.
- Request-body handling using Content-Length.
- HTTP response generation.
- Status-code handling.
- Basic malformed-request handling.
- Request-size limits.
- Basic routing.
- Multiple sequential HTTP client connections.

### Current Limitations

- Only one HTTP request is processed per connection.
- The HTTP connection is closed after the response.
- Client connections are handled sequentially.
- Concurrent client handling is not implemented.
- Chunked Transfer-Encoding is not supported.
- HTTPS/TLS is not implemented.
- Authentication is not implemented.
- Persistent application-level storage is not implemented.
- The HTTP parser does not implement every requirement of the complete HTTP specification.
- Production-level timeout, resource-management, and security hardening are outside the current scope.

These limitations define the current learning project scope. They do not imply production readiness.

---

## 22. Future Architecture — Stage 3

The next development stage focuses on improving the server's ability to handle multiple clients efficiently.

The current architecture uses blocking socket operations and sequential client handling.

Stage 3 will explore ways to allow multiple client connections to make progress concurrently.

### Planned Areas

**1. Concurrent Client Handling**

Allow multiple clients to be handled at the same time instead of processing one client session at a time.

**2. Multithreading**

Explore using multiple threads to handle client connections.

**3. Non-Blocking Sockets**

Understand how non-blocking socket operations work and how they differ from blocking operations.

**4. Event-Driven Architecture**

Explore an architecture in which the server responds to socket events rather than waiting synchronously for each operation.

**5. Connection Management**

Improve how client connections are tracked, handled, and released.

**6. Thread Safety**

Understand shared resources, synchronization, and race conditions when multiple threads access common data.

**7. Performance Testing**

Measure server performance under different client loads.

**8. Load and Stress Testing**

Evaluate how the server behaves when many clients connect and exchange data.

These features will be added to the architecture as they are implemented and tested.

---

## Conclusion

NullMesh has evolved from a basic TCP server into an HTTP server built on top of a custom TCP communication layer.

The project provides practical experience with:

- TCP socket programming.
- Client-server communication.
- Cross-platform networking.
- Socket lifecycle management.
- TCP byte-stream behavior.
- Message framing.
- Reliable data transmission.
- HTTP request parsing.
- HTTP response generation.
- Routing.
- Request-body handling.
- Error handling.
- Sequential client management.

The architecture is intentionally developed in stages so that each networking concept can be understood before introducing more advanced functionality.

The next objective is to strengthen the server architecture through concurrency, connection management, and performance experiments.

**Learn. Build. Experiment. Improve.**
