# NullMesh — Experiments

This document records practical experiments performed while building and understanding the NullMesh TCP/HTTP server.

Each experiment describes its objective, setup, procedure, expected behavior, and actual observations.

The experiments are organized chronologically to preserve the learning process, from basic TCP communication to HTTP request handling.

---

# Stage 1 — TCP Server

## Experiment 1: TCP Communication Between Two Terminals

### Objective

Understand how two programs communicate using a TCP connection.

### Tools

- Two terminal windows.
- TCP client and server programs.
- Python for testing the client connection.

### Procedure

1. Start the NullMesh TCP server in the first terminal.
2. Open a second terminal.
3. Run a Python client to connect to the server.
4. Send a message to the server.
5. Observe the server response.

**Windows command:**

```cmd
py -c "import socket; s=socket.create_connection(('127.0.0.1',8080)); s.sendall(b'Hello NullMesh!\n'); print(s.recv(1024).decode()); s.close()"
```

**Linux command:**

```bash
python3 -c "import socket; s=socket.create_connection(('127.0.0.1',8080)); s.sendall(b'Hello NullMesh!\n'); print(s.recv(1024).decode()); s.close()"
```

### Expected Result

- The client establishes a TCP connection with the server.
- The client sends a message.
- The server receives and processes the message.
- The server sends a response.
- The client displays the response.

### Actual Result

Record the actual output observed during testing.

### Learning Outcome

- Understood basic client-server communication.
- Observed how TCP establishes a connection.
- Learned how data is exchanged between two programs.
- Understood the role of IP addresses and port numbers.

---

## Experiment 2: TCP Socket Creation

### Objective

Understand how a TCP socket is created programmatically.

### Concept

A socket is an endpoint used by a program to communicate over a network.

In C++, the `socket()` function creates a socket.

### Procedure

1. Initialize the networking environment where required.
2. Call `socket()` to create a TCP socket.
3. Check whether socket creation was successful.
4. Store the returned socket handle for subsequent operations.

### Example

```cpp
Socket serverSocket = socket(
    AF_INET,
    SOCK_STREAM,
    IPPROTO_TCP
);
```

### Expected Result

- A valid socket handle is returned if socket creation succeeds.
- An invalid socket value is returned if socket creation fails.

### Actual Result

Record whether socket creation succeeded and any error observed.

### Learning Outcome

- Understood socket creation.
- Learned the purpose of `AF_INET`.
- Learned the purpose of `SOCK_STREAM`.
- Understood the role of `IPPROTO_TCP`.

---

## Experiment 3: Binding a Socket to a Port

### Objective

Understand how a server associates its socket with a local IP address and port.

### Concept

The `bind()` function assigns a local address to a socket.

A server needs to bind to a port so that clients can connect to the service through that port.

### Procedure

1. Create a TCP socket.
2. Initialize a `sockaddr_in` structure.
3. Set the address family to `AF_INET`.
4. Set the IP address to `INADDR_ANY`.
5. Set the port using `htons()`.
6. Call `bind()`.

### Example

```cpp
sockaddr_in serverAddress{};

serverAddress.sin_family = AF_INET;
serverAddress.sin_addr.s_addr = INADDR_ANY;
serverAddress.sin_port = htons(8080);

bind(
    serverSocket,
    reinterpret_cast<sockaddr*>(&serverAddress),
    sizeof(serverAddress)
);
```

### Expected Result

The socket is successfully associated with port `8080`.

### Actual Result

Record whether binding succeeded or failed.

### Learning Outcome

- Understood the purpose of `bind()`.
- Learned how an IP address and port are assigned to a socket.
- Understood why network byte order conversion is required for port numbers.

---

## Experiment 4: Listening for Incoming Connections

### Objective

Understand how a TCP server waits for incoming client connections.

### Concept

The `listen()` function places a bound TCP socket into listening mode.

The backlog parameter specifies the requested limit for pending connections waiting to be accepted. Actual behavior is operating-system dependent.

### Procedure

1. Create a TCP socket.
2. Bind it to a local port.
3. Call `listen()`.

### Example

```cpp
listen(serverSocket, SOMAXCONN);
```

### Expected Result

The socket enters listening mode and becomes ready to receive connection requests.

### Actual Result

Record whether the server successfully entered listening mode.

### Learning Outcome

- Understood the purpose of `listen()`.
- Learned the difference between a bound socket and a listening socket.
- Understood the role of the backlog parameter.

---

## Experiment 5: Accepting a Client Connection

### Objective

Understand how a server accepts an incoming TCP connection.

### Concept

The `accept()` function accepts a pending client connection.

It returns a new connected socket used for communication with that client. The original listening socket remains available to accept additional clients.

### Procedure

1. Start the server.
2. Create a client connection.
3. Call `accept()` on the server.
4. Store the returned connected socket.
5. Use the connected socket for communication.

### Example

```cpp
Socket clientSocket = accept(
    serverSocket,
    nullptr,
    nullptr
);
```

### Expected Result

The server accepts the incoming connection and receives a valid connected socket.

### Actual Result

Record whether the client connection was accepted successfully.

### Learning Outcome

- Understood the purpose of `accept()`.
- Learned the difference between a listening socket and a connected socket.
- Understood how a server establishes communication with a client.

---

## Experiment 6: Receiving Data from a Client

### Objective

Understand how a TCP server receives data sent by a client.

### Concept

The `recv()` function receives bytes from a connected socket.

It returns the number of bytes received, `0` when the peer has closed its sending direction, or an error indication when receiving fails.

TCP is a byte stream. A single `recv()` call is not guaranteed to return an entire application message.

### Procedure

1. Establish a TCP connection.
2. Send data from the client.
3. Call `recv()` on the server.
4. Check the returned byte count.
5. Process the received bytes.

### Example

```cpp
char buffer[1024];

int bytesReceived = recv(
    clientSocket,
    buffer,
    sizeof(buffer),
    0
);
```

### Expected Result

The server receives the bytes sent by the client.

### Actual Result

Record the number of bytes received and the message displayed.

### Learning Outcome

- Understood the purpose of `recv()`.
- Learned how data is received through a connected socket.
- Understood why the returned byte count must be checked.
- Learned that TCP does not preserve application message boundaries.

---

## Experiment 7: Sending Data to a Client

### Objective

Understand how a TCP server sends a response to a connected client.

### Concept

The `send()` function transmits bytes through a connected socket.

A successful call may send fewer bytes than requested. Therefore, reliable applications must handle partial sends.

### Procedure

1. Establish a TCP connection.
2. Prepare a response message.
3. Call `send()` to transmit the response.
4. Check the returned byte count.
5. Handle partial sends when necessary.

### Example

```cpp
const char* message = "Hello from NullMesh!\n";

send(
    clientSocket,
    message,
    static_cast<int>(strlen(message)),
    0
);
```

### Expected Result

The server sends the response to the client.

### Actual Result

Record whether the client received the expected response.

### Learning Outcome

- Understood the purpose of `send()`.
- Learned how a server transmits data.
- Understood why partial sends must be handled.

---

## Experiment 8: Closing a TCP Connection

### Objective

Understand how a TCP connection and its associated socket are closed.

### Concept

A socket must be closed when it is no longer needed.

Windows uses `closesocket()`, while POSIX systems use `close()`.

### Procedure

1. Establish a TCP connection.
2. Exchange data between the client and server.
3. Close the connected socket.
4. Observe the behavior of the client and server.

### Expected Result

The connected socket is released and the connection is terminated appropriately.

### Historical Observation

In the original implementation, the server handled a single client and then terminated its execution.

This behavior belonged to the initial learning version and should not be confused with the later persistent server implementation.

### Current Design

The server is designed to continue running after a client disconnects, allowing additional clients to connect sequentially.

### Learning Outcome

- Understood socket cleanup.
- Learned the platform-specific socket closing functions.
- Understood the importance of releasing network resources.

---

## Experiment 9: Complete TCP Server Test

### Objective

Combine the individual socket operations into a complete TCP server.

### Procedure

1. Initialize the networking environment.
2. Create a TCP socket.
3. Bind the socket to port `8080`.
4. Start listening for connections.
5. Accept a client.
6. Receive the client's message.
7. Send a response.
8. Close the connected client socket.
9. Continue accepting clients while the server is running.
10. Shut down the server gracefully.

### Expected Result

The server should:

- Start successfully.
- Listen on port `8080`.
- Accept an incoming client connection.
- Receive and process the client's message.
- Send a response.
- Handle client disconnection.
- Continue running for subsequent clients.

### Historical Observation

The initial implementation handled one client and exited.

The later implementation introduced persistent server operation and sequential client handling.

### Current Design

The server follows a repeated accept-and-handle lifecycle:

```text
Start Server
     |
     v
Create Socket
     |
     v
Bind Socket
     |
     v
Listen
     |
     v
Accept Client
     |
     v
Receive Messages
     |
     v
Send Responses
     |
     v
Close Client Socket
     |
     v
Accept Next Client
```

### Actual Result

Record the results of the current implementation, including the number of clients tested and any observed errors.

### Learning Outcome

- Understood the complete TCP server lifecycle.
- Connected individual socket operations into one working program.
- Learned how a server can remain active and serve multiple clients sequentially.

---

## Experiment 10: Cross-Platform Build Configuration

### Objective

Understand how to configure a C++ networking application for Windows and Linux.

### Concept

Windows and POSIX systems use different socket APIs.

Windows uses Winsock, while Linux and other POSIX systems use POSIX socket functions.

Conditional compilation allows platform-specific code to be selected during compilation.

### Procedure

1. Configure the project using CMake.
2. Use platform-specific headers and socket functions.
3. Link the Windows socket library when building on Windows.
4. Build the project.
5. Run the executable on the available platform.

### Windows Configuration

```cmake
if(WIN32)
    target_link_libraries(NullMesh PRIVATE ws2_32)
endif()
```

### Example Platform Selection

```cpp
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif
```

### Expected Result

The project should compile using the appropriate networking API for the target operating system.

### Actual Result

Record the build and runtime results separately for each operating system.

| Platform | Build Result | Runtime Result |
|---|---|---|
| Windows | Record actual result | Record actual result |
| Linux | Record actual result | Record actual result |

### Learning Outcome

- Understood platform-specific networking APIs.
- Learned conditional compilation.
- Understood how CMake handles platform-specific linking.
- Improved cross-platform C++ development knowledge.

---

## Stage 1 — TCP Experiment Summary

| Experiment | Topic | Result |
|---|---|---|
| 1 | TCP communication between terminals | Record actual result |
| 2 | TCP socket creation | Record actual result |
| 3 | Binding a socket | Record actual result |
| 4 | Listening for connections | Record actual result |
| 5 | Accepting a client | Record actual result |
| 6 | Receiving data | Record actual result |
| 7 | Sending data | Record actual result |
| 8 | Closing a connection | Record actual result |
| 9 | Complete TCP server | Record actual result |
| 10 | Cross-platform build | Record actual result |

---

# Stage 2 — HTTP Server

## Experiment 11: Communicating with the HTTP Server Through a Browser

### Objective

Understand how a web browser communicates with an HTTP server.

### Tools

- NullMesh HTTP server.
- Web browser.
- Localhost.
- Port `8080`.

### Procedure

1. Start the NullMesh HTTP server.
2. Open a web browser.
3. Enter the following address:

```text
http://localhost:8080/
```

4. Observe the response displayed by the browser.
5. Test another route:

```text
http://localhost:8080/hello
```

### Expected Result

The browser sends an HTTP GET request to the server.

The server parses the request, identifies the requested route, and returns an HTTP response.

### Actual Result

Record the response displayed by the browser.

### Learning Outcome

- Understood how browsers communicate with HTTP servers.
- Learned that HTTP operates over TCP in this project.
- Observed the relationship between a URL, an HTTP request, and an HTTP response.

---

## Experiment 12: Handling HTTP GET Requests

### Objective

Understand how an HTTP server processes GET requests.

### Concept

GET is an HTTP method used to request a resource from a server.

NullMesh currently supports the following GET routes:

| Route | Expected Purpose |
|---|---|
| `/` | Return the homepage |
| `/hello` | Return a hello message |
| Unknown route | Return 404 Not Found |

### Procedure

1. Start the HTTP server.
2. Open a browser.
3. Visit the homepage:

```text
http://localhost:8080/
```

4. Visit the hello route:

```text
http://localhost:8080/hello
```

5. Visit an unknown route:

```text
http://localhost:8080/unknown
```

### Expected Result

- `/` returns the homepage.
- `/hello` returns a hello message.
- An unknown route returns an HTTP 404 response.

### Actual Result

Record the actual status codes and response bodies.

### Learning Outcome

- Understood the GET method.
- Learned basic URL path handling.
- Understood how routing connects requests to server functionality.

---

## Experiment 13: Handling HTTP POST Requests

### Objective

Understand how an HTTP server receives and processes POST requests.

### Concept

POST is an HTTP method commonly used to submit data to a server.

The request body carries the submitted data.

NullMesh currently supports:

- `POST /echo`
- `POST /submit`

### Procedure A: Testing the Echo Route

Run the following command on Windows:

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

On Linux:

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

### Procedure B: Testing the Submit Route

Windows:

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

Linux:

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

### Expected Result

- `/echo` returns the submitted request body.
- `/submit` processes the submitted data and returns a response.
- The submit route is intended to return HTTP 201 Created.

### Actual Result

Record the actual response body and status code.

### Learning Outcome

- Understood the POST method.
- Learned how data is transmitted in an HTTP request body.
- Observed how different routes can process submitted data.

---

## Experiment 14: HTTP Request Header Parsing

### Objective

Understand how an HTTP server reads and parses request headers.

### Concept

An HTTP request contains:

1. Request line.
2. Headers.
3. Empty line separating headers from the body.
4. Optional request body.

Example:

```http
POST /echo HTTP/1.1
Host: localhost:8080
Content-Type: text/plain
Content-Length: 14

Hello NullMesh!
```

The request line contains:

- Method: `POST`
- Path: `/echo`
- HTTP version: `HTTP/1.1`

Headers provide additional information about the request.

### Procedure

1. Send an HTTP request to NullMesh.
2. Observe the raw request received by the server.
3. Identify the request line.
4. Parse the method, path, and HTTP version.
5. Parse individual headers.
6. Identify the empty line separating headers and body.

### Expected Result

The server should identify the request line and parse the headers separately.

### Actual Result

Record the parsed method, path, version, and headers.

### Learning Outcome

- Understood HTTP request structure.
- Learned the difference between a request line and headers.
- Understood how HTTP metadata is extracted from incoming data.

---

## Experiment 15: HTTP Request Body Handling

### Objective

Understand how an HTTP server receives the complete request body.

### Concept

The `Content-Length` header specifies the length of the request body in bytes.

A server must not assume that the entire body arrives in one `recv()` call.

It must continue receiving data until the declared body length has arrived or the connection ends.

### Procedure

1. Send a POST request containing a request body.
2. Include a `Content-Length` header.
3. Let the server parse the request headers.
4. Read the declared body length.
5. Continue receiving data until the complete body has been received.
6. Process the body.

### Expected Result

The server should receive and process the complete request body.

### Actual Result

Record the submitted body and the response returned by the server.

### Learning Outcome

- Understood the role of `Content-Length`.
- Learned why TCP data may arrive in multiple reads.
- Understood how HTTP body reception differs from simply receiving one TCP message.

---

## Experiment 16: HTTP Response Status Codes

### Objective

Understand how an HTTP server communicates the result of a request using status codes.

### Concept

An HTTP response contains a status code that indicates the result of the request.

NullMesh uses status codes according to the request outcome.

### Status Codes to Test

| Status Code | Meaning | Test Scenario |
|---|---|---|
| 200 OK | Request succeeded | Successful GET or echo request |
| 201 Created | Resource created or submission accepted as implemented | `POST /submit` |
| 400 Bad Request | Invalid request | Malformed request, if handled |
| 404 Not Found | Requested route does not exist | Unknown route |
| 405 Method Not Allowed | Method not allowed for a route | Only if implemented |
| 413 Content Too Large | Request content exceeds allowed limit | Only if implemented |
| 501 Not Implemented | Functionality is not supported | Unsupported Transfer-Encoding, if implemented |

### Procedure

1. Send a valid GET request.
2. Send a valid POST request.
3. Send a request to an unknown route.
4. Test malformed or unsupported requests where supported.
5. Observe the returned HTTP status codes.

### Expected Result

The server should return an appropriate status code for each implemented request outcome.

### Actual Result

Record only the status codes observed during testing.

### Learning Outcome

- Understood HTTP response status codes.
- Learned how servers communicate success and failure.
- Understood the difference between a successful request and an unsupported or invalid request.

---

## Experiment 17: Multiple Sequential HTTP Clients

### Objective

Verify that the HTTP server can handle multiple clients sequentially without terminating after the first client.

### Concept

Sequential handling means the server handles one client at a time.

After completing a client's request and closing that connection, it accepts another client.

This is different from concurrent handling, where multiple clients can be served at the same time.

### Procedure

1. Start the NullMesh HTTP server.
2. Open a browser and visit:

```text
http://localhost:8080/
```

3. Send a request using Python.
4. Open another browser tab or terminal.
5. Send another HTTP request.
6. Observe whether the server continues running and responds to subsequent clients.

### Expected Result

- The first client receives a response.
- The server closes the first client connection.
- The server remains active.
- The next client can connect and receive a response.

### Actual Result

Record the number of clients tested and whether all received responses.

### Learning Outcome

- Understood sequential client handling.
- Learned that a persistent server can serve multiple clients without requiring concurrent execution.
- Understood the difference between persistent operation and concurrency.

---

## Experiment 18: Handling Unknown Routes

### Objective

Verify that the server handles requests for routes that do not exist.

### Concept

An HTTP server should identify whether the requested route is supported.

If a requested resource or route does not exist, the server should return an appropriate response.

The standard status code for a missing resource is `404 Not Found`.

### Procedure

1. Start the HTTP server.
2. Open a browser.
3. Visit:

```text
http://localhost:8080/unknown
```

4. Observe the returned response.
5. Test another unsupported path if required.

### Expected Result

The server should return HTTP 404 Not Found for an unknown route.

### Actual Result

Record the status code and response body.

### Learning Outcome

- Understood route matching.
- Learned how unknown routes are handled.
- Understood the purpose of HTTP 404.

---

## Experiment 19: Malformed and Oversized HTTP Requests

### Objective

Understand how an HTTP server handles invalid or excessively large requests.

### Concept

A server should validate incoming requests before processing them.

Malformed requests may contain invalid request lines or headers.

Oversized requests may exceed configured header or body limits.

NullMesh includes basic request validation and size protections. The exact response depends on the validation path implemented.

### Test Cases

| Test Case | Description | Expected Behavior |
|---|---|---|
| Invalid request line | Send a request with an invalid request line | Reject the request |
| Missing Host header | Send an HTTP/1.1 request without Host | Reject the request |
| Malformed header | Send an invalid header | Reject the request |
| Oversized headers | Send headers exceeding the configured limit | Reject the request |
| Oversized body | Send a body exceeding the configured limit | Reject the request |
| Unsupported Transfer-Encoding | Send a request using unsupported transfer encoding | Reject or report unsupported functionality |

### Procedure

1. Start the HTTP server.
2. Send requests containing invalid request data.
3. Test requests with missing or malformed headers.
4. Test requests exceeding the configured size limits.
5. Test unsupported transfer encoding.
6. Record the server response and whether the connection is closed appropriately.

### Expected Result

The server should reject invalid or unsupported requests without crashing.

### Actual Result

Record each tested request, returned status code, response body, and connection behavior.

Do not mark a test as successful until the actual behavior has been observed.

### Learning Outcome

- Understood basic HTTP request validation.
- Learned why request-size limits are important.
- Understood how malformed requests should be handled.
- Learned that unsupported protocol features should be rejected explicitly.

---

## Stage 2 — HTTP Experiment Summary

| Experiment | Topic | Result |
|---|---|---|
| 11 | Browser communication | Record actual result |
| 12 | HTTP GET requests | Record actual result |
| 13 | HTTP POST requests | Record actual result |
| 14 | HTTP header parsing | Record actual result |
| 15 | Request body handling | Record actual result |
| 16 | HTTP response status codes | Record actual result |
| 17 | Multiple sequential clients | Record actual result |
| 18 | Unknown routes | Record actual result |
| 19 | Malformed and oversized requests | Record actual result |

---

# Additional Experiments — Recommended

The following experiments can provide further coverage of HTTP behavior. They should be added to the completed experiment record only after implementation and testing.

## Experiment 20: HTTP/1.0 and HTTP/1.1 Version Handling

### Objective

Understand how HTTP versions are represented and handled in requests.

### Test Cases

- Send an HTTP/1.0 request.
- Send an HTTP/1.1 request.
- Send a request with an unsupported HTTP version.
- Check the HTTP/1.1 Host header requirement.

### Learning Outcome

Understand HTTP version handling and differences in request requirements.

---

## Experiment 21: HTTP Connection Lifecycle

### Objective

Understand how NullMesh manages the lifetime of an HTTP connection.

### Procedure

1. Connect to the HTTP server.
2. Send one HTTP request.
3. Receive the HTTP response.
4. Observe whether the connection remains open or closes.
5. Attempt to send another request on the same connection.

### Expected Result

The current NullMesh HTTP implementation handles one HTTP request per connection and closes the connection after sending the response.

### Learning Outcome

Understand the difference between a persistent TCP server and a persistent HTTP connection.

---

## Experiment 22: Invalid Content-Length Handling

### Objective

Understand how the server handles invalid `Content-Length` values.

### Test Cases

- Missing Content-Length for a request that requires a body.
- Non-numeric Content-Length.
- Negative Content-Length.
- Content-Length exceeding the configured limit.

### Learning Outcome

Understand request-body validation and safe handling of declared body sizes.

---

## Experiment 23: Unsupported Transfer-Encoding

### Objective

Understand how the server responds to HTTP transfer encodings that it does not support.

### Procedure

1. Send an HTTP request containing a `Transfer-Encoding` header.
2. Observe whether the server recognizes the header.
3. Record the response.
4. Verify that the server does not incorrectly process the request body as if it were a normal Content-Length body.

### Expected Result

The current implementation rejects unsupported Transfer-Encoding with HTTP 501 Not Implemented.

### Learning Outcome

Understand that HTTP supports different ways of framing request bodies and that a server must explicitly support the framing method it accepts.

---

## Experiment 24: Multiple Requests and Client Sessions

### Objective

Understand the difference between multiple clients and multiple HTTP requests on one connection.

### Procedure

1. Start the HTTP server.
2. Connect one client.
3. Send an HTTP request.
4. Receive the response.
5. Attempt to send another request using the same connection.
6. Observe the connection behavior.
7. Connect a new client and send another request.

### Expected Result

The current implementation processes one HTTP request per connection and closes the connection after the response. A new request requires a new connection.

### Learning Outcome

Understand the current connection lifecycle and identify a possible area for future HTTP improvements.

---

# Technical Observations

## TCP Observations

1. TCP provides reliable, ordered byte-stream communication.
2. TCP does not preserve application-level message boundaries.
3. A single `recv()` call may return fewer bytes than expected.
4. A single `send()` call may transmit fewer bytes than requested.
5. A server needs to handle partial sends and receive operations appropriately.
6. A listening socket and a connected client socket serve different purposes.
7. A persistent server can handle multiple clients sequentially.
8. Sequential client handling does not mean multiple clients are processed simultaneously.
9. Client disconnections must be handled without terminating the entire server.
10. Socket resources must be released correctly.

## HTTP Observations

1. HTTP is an application-layer protocol.
2. In NullMesh, HTTP communication takes place over TCP.
3. An HTTP request contains a request line, headers, a blank line, and an optional body.
4. The request line identifies the method, path, and HTTP version.
5. Headers provide additional request information.
6. `Content-Length` specifies the request body length in bytes.
7. A server must receive the complete body before processing it.
8. HTTP status codes communicate the outcome of a request.
9. Routing connects request paths to server functionality.
10. HTTP request parsing must validate incoming data.
11. The current implementation supports GET and POST.
12. The current implementation supports Content-Length-based request bodies.
13. Unsupported Transfer-Encoding is rejected.
14. The current implementation processes one HTTP request per connection.
15. The current HTTP server handles clients sequentially rather than concurrently.

---

# Test Evidence

Screenshots and test outputs can be stored in the following directory:

```text
screenshots/
├── stage-1-server-test.png
├── stage-1-client-test.png
├── stage-2-get-request.png
├── stage-2-post-request.png
├── stage-2-unknown-route.png
└── stage-2-sequential-clients.png
```

Add screenshots only after the corresponding experiment has actually been performed.

For each screenshot, record:

- Experiment number.
- Test performed.
- Expected result.
- Actual result.
- Any unexpected behavior.

---

# Current Implementation Limitations

The following limitations describe the current project scope.

- HTTP/1.1 connection persistence is not implemented.
- Only one HTTP request is processed per connection.
- Client connections are handled sequentially.
- Concurrent client handling is not implemented.
- Request bodies are handled using Content-Length.
- Chunked Transfer-Encoding is not supported.
- HTTPS/TLS is not implemented.
- Authentication is not implemented.
- Persistent application-level storage is not implemented.
- The HTTP parser does not aim to implement every requirement of the complete HTTP specification.
- Production-level timeout, resource-management, and security hardening are outside the current scope.

These limitations are intentional boundaries of the current learning stages, not claims that the server is production-ready.

---

# Stage 3 — Advanced HTTP Server (Planned)

The next stage focuses on improving the server's ability to handle multiple clients and manage connections efficiently.

Planned areas of experimentation:

1. Concurrent client handling.
2. Multithreading.
3. Non-blocking sockets.
4. Event-driven server architecture.
5. Connection management.
6. Thread safety and shared resources.
7. Performance testing.
8. Load and stress testing.

These experiments will be documented after the corresponding features are implemented and tested.

---

# Conclusion

The experiments document the development of NullMesh from basic TCP communication to an HTTP server capable of processing GET and POST requests.

The project provides practical experience with:

- TCP socket programming.
- Client-server communication.
- Cross-platform networking.
- Socket lifecycle management.
- HTTP request parsing.
- HTTP response generation.
- Routing.
- Request-body handling.
- Error handling.
- Sequential client management.

The next objective is to strengthen the server architecture through concurrency, connection management, and performance experiments.

**Learn. Build. Experiment. Improve.**
