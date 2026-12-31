# NullMesh — Experiments

This document records practical experiments performed while building and understanding the NullMesh TCP server.

Each experiment describes its objective, setup, procedure, expected behavior, and actual observations.

---

# Experiment 1: TCP Communication Between Two Terminals

## Objective

Understand how two programs communicate using a TCP connection.

## Tools

- Two terminal windows.
- TCP client and server programs.
- Python socket module.

## Setup

A basic TCP communication experiment was performed using two terminals.

The first terminal runs the server, while the second terminal runs a Python client.

## Procedure

1. Start the TCP server.
2. Connect to the server using a Python socket client.
3. Send a message from the client.
4. Observe the message received by the server.
5. Observe the response received by the client.

## Test Command

```bash
python3 -c 'import socket; s=socket.create_connection(("127.0.0.1", 8080)); s.sendall(b"Hello NullMesh!"); print(s.recv(1024).decode()); s.close()'
```

## Expected Behavior

- The client establishes a TCP connection with the server.
- The client sends a message.
- The server receives and displays the message.
- The server sends a response.
- The client receives the response.

## Actual Observations

The experiment was successfully performed in GitHub Codespaces on Linux.

Client message:

```text
Hello NullMesh!
```

Server output:

```text
TCP socket created successfully!
Socket bound to port 8080!
Server is listening on port 8080!
Client connected successfully!
Client says: Hello NullMesh!
Response sent to client!
```

Client response:

```text
Message received by NullMesh!
```

## Conclusion

This experiment demonstrated successful TCP communication between two separate programs running on the same computer.

---

# Experiment 2: TCP Socket Creation

## Objective

Understand how a C++ application creates a TCP socket using the operating system's socket API.

## Functions Used

**Windows:**

```cpp
WSAStartup();
socket();
closesocket();
WSACleanup();
```

**Linux:**

```cpp
socket();
close();
```

## Procedure

1. Initialize Winsock on Windows.
2. Create a TCP socket using `socket()`.
3. Check whether the returned socket is valid.
4. Print a success or error message.
5. Close the socket when finished.
6. Clean up Winsock resources on Windows.

## Actual Observations

The complete TCP server successfully created a socket in the Linux Codespaces environment.

Output:

```text
TCP socket created successfully!
```

## Conclusion

This experiment demonstrated how an application requests a TCP socket from the operating system.

---

# Experiment 3: Binding a Socket to a Port

## Objective

Understand how a server assigns a local IP address and port to a socket.

## Functions Used

```cpp
socket();
bind();
```

## Configuration

```text
Address Family: IPv4
IP Address:     INADDR_ANY
Port:           8080
```

## Procedure

1. Create a TCP socket.
2. Configure the IPv4 address structure.
3. Set the port using `htons()`.
4. Call `bind()`.
5. Check the return value.

## Actual Observations

The server successfully bound its socket to port `8080`.

Output:

```text
Socket bound to port 8080!
```

## Conclusion

This experiment demonstrated how a server associates its socket with a local address and port.

---

# Experiment 4: Listening for Connections

## Objective

Understand how a TCP socket is prepared to accept incoming client connections.

## Functions Used

```cpp
bind();
listen();
```

## Procedure

1. Create and bind a TCP socket.
2. Call `listen()`.
3. Check whether the operation succeeded.
4. Attempt to connect using a TCP client.

## Actual Observations

The server successfully entered listening mode.

Output:

```text
Server is listening on port 8080!
```

The server waited for a client connection before continuing to the `accept()` operation.

## Conclusion

This experiment demonstrated the difference between assigning a local address and preparing a socket to listen for connections.

---

# Experiment 5: Accepting a Client Connection

## Objective

Understand how a server accepts a client's TCP connection.

## Functions Used

```cpp
listen();
accept();
```

## Procedure

1. Start the TCP server.
2. Allow it to reach the blocking `accept()` operation.
3. Connect using the Python client.
4. Observe when `accept()` returns.

## Actual Observations

The server successfully accepted the Python client's connection.

Output:

```text
Client connected successfully!
```

The server used the newly returned client socket for communication.

## Conclusion

This experiment demonstrated how a server accepts a client connection and obtains a separate socket for communication.

---

# Experiment 6: Receiving Data from a Client

## Objective

Understand how a server receives data sent by a connected client.

## Functions Used

```cpp
accept();
recv();
```

## Procedure

1. Start the TCP server.
2. Connect a client.
3. Call `recv()` on the connected client socket.
4. Send text from the client.
5. Display the received data.

## Actual Observations

The Python client sent:

```text
Hello NullMesh!
```

The server displayed:

```text
Client says: Hello NullMesh!
```

The server successfully received and displayed the client's message.

## Conclusion

This experiment demonstrated how the server receives bytes through a connected TCP socket.

---

# Experiment 7: Sending Data to a Client

## Objective

Understand how a server sends data to a connected client.

## Functions Used

```cpp
send();
```

## Procedure

1. Start the TCP server.
2. Connect a client.
3. Prepare a response message.
4. Send the response using the connected client socket.
5. Observe the received message in the client terminal.

## Actual Observations

The server sent:

```text
Message received by NullMesh!
```

The client successfully received and displayed the response.

Server output:

```text
Response sent to client!
```

## Conclusion

This experiment demonstrated successful data transmission from the server to the client.

---

# Experiment 8: Closing a TCP Connection

## Objective

Understand how sockets are closed after communication.

## Functions Used

**Windows:**

```cpp
closesocket();
WSACleanup();
```

**Linux:**

```cpp
close();
```

## Procedure

1. Start the TCP server.
2. Connect a client.
3. Exchange data.
4. Close the client socket.
5. Close the server's client socket and listening socket.
6. Perform platform-specific cleanup.

## Actual Observations

The Python client completed its communication and closed its socket.

The server closed its client socket and listening socket after processing the connection.

The server process then exited.

## Conclusion

This experiment demonstrated socket cleanup after a completed client-server exchange.

---

# Experiment 9: Complete TCP Server Test

## Objective

Test the complete TCP server lifecycle from socket creation to communication and cleanup.

## Procedure

1. Initialize Winsock on Windows, if applicable.
2. Create the server socket.
3. Bind it to an IPv4 address and port.
4. Start listening.
5. Accept a client connection.
6. Receive data from the client.
7. Process the received data.
8. Send a response.
9. Close the connected socket.
10. Close the listening socket.
11. Clean up platform-specific resources.

## Actual Observations

The complete server was successfully compiled and tested in GitHub Codespaces on Linux.

Client-to-server communication and server-to-client response transmission both worked successfully.

The server handled one client connection and then exited.

## Conclusion

This experiment verified the basic TCP server lifecycle, including socket creation, binding, listening, accepting, receiving, sending, and cleanup.

---

# Experiment 10: Cross-Platform Build Configuration

## Objective

Prepare NullMesh to use the appropriate socket API on Windows and Linux.

## Technologies Used

- C++17
- CMake
- Winsock
- POSIX sockets

## Implementation

Platform-specific code is selected using the `_WIN32` preprocessor definition.

Windows uses Winsock, while Linux uses POSIX socket headers and functions.

CMake links the Windows Winsock library using:

```cmake
if(WIN32)
    target_link_libraries(NullMesh PRIVATE ws2_32)
endif()
```

## Actual Observations

The cross-platform implementation successfully compiled in GitHub Codespaces on Linux.

Build commands:

```bash
cmake -S . -B build
cmake --build build
```

Result:

```text
[100%] Built target NullMesh
```

The Windows version previously compiled, but execution of the locally built executable was blocked by Windows Smart App Control. The new cross-platform implementation has not yet been independently verified through a successful Windows runtime test.

## Conclusion

This experiment established a cross-platform socket abstraction for Windows and Linux, with successful Linux compilation and runtime testing.

---

# Experiment Results

| Experiment | Actual Result |
|---|---|
| TCP communication between terminals | Successful using Python client |
| Socket creation | Successful on Linux |
| Binding to port 8080 | Successful |
| Listening for connections | Successful |
| Accepting a client | Successful |
| Receiving client data | Successful |
| Sending server response | Successful |
| Closing a connection | Completed successfully |
| Complete TCP server test | Successful on Linux |
| Cross-platform build configuration | Linux build successful; Windows runtime verification pending |

---

# Technical Observations

- `socket()` creates the communication endpoint.
- `bind()` associates the server socket with a local address and port.
- `listen()` prepares the socket to accept incoming connections.
- Blocking `accept()` waits until a client connects.
- `accept()` returns a new socket for communication with the connected client.
- `recv()` receives bytes from the TCP connection.
- `send()` transmits bytes through the connected socket.
- TCP is a byte stream and does not automatically preserve application message boundaries.
- A successful `send()` does not necessarily mean that the entire message was sent.
- Windows and Linux use different socket cleanup functions and error-reporting mechanisms.
- The current implementation handles one client connection before shutting down.

---

# Test Evidence

## 1. Server Terminal

The server successfully created a TCP socket, bound to port 8080, listened for a client, received its message, and sent a response.

![NullMesh TCP Server Test](screenshots/stage-1-server-test.png)

# Stage 2 — HTTP Server Experiments

The following experiments document the development and testing of the HTTP server built on top of the TCP server.

These experiments focus on HTTP requests, request parsing, response generation and client-server communication.

---

# Experiment 11: Accessing the HTTP Server Through a Browser

## Objective

Understand how a browser communicates with an HTTP server.

## Tools

- NullMesh HTTP server.
- Web browser.
- Localhost.

## Procedure

1. Start the NullMesh server.
2. Open a browser.
3. Visit `http://localhost:8080/`.
4. Observe the webpage returned by the server.
5. Visit `http://localhost:8080/hello`.

## Expected Behavior

- The browser establishes a TCP connection.
- The browser sends an HTTP GET request.
- NullMesh receives and parses the request.
- The server generates an HTTP response.
- The browser displays the returned content.

## Actual Observations

**Status: Pending local verification.**

Record the browser output and server logs after testing.

## Conclusion

This experiment demonstrates how a browser communicates with a server using HTTP over TCP.

---

# Experiment 12: HTTP GET Request

## Objective

Understand how the GET method retrieves resources from a server.

## Test Endpoint

```text
GET /hello
```

## Procedure

1. Start the server.
2. Open `http://localhost:8080/hello`.
3. Observe the response.
4. Check the server logs.

## Expected Behavior

The server should:

- Identify the GET method.
- Extract the `/hello` path.
- Find the matching route.
- Generate a `200 OK` response.
- Return the hello message.

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates HTTP GET request handling and route processing.

---

# Experiment 13: HTTP POST Request

## Objective

Understand how a client submits data to an HTTP server.

## Test Endpoint

```text
POST /echo
```

## Test Command

```bash
curl -X POST http://localhost:8080/echo -d "Hello NullMesh!"
```

## Expected Behavior

The server should:

1. Receive the POST request.
2. Parse the request headers.
3. Read the Content-Length value.
4. Receive the complete request body.
5. Return the submitted body.

Expected response:

```text
Hello NullMesh!
```

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates how an HTTP server receives and processes submitted data.

---

# Experiment 14: HTTP Request Header Parsing

## Objective

Understand how an HTTP server extracts information from request headers.

## Example Request

```http
GET /hello HTTP/1.1
Host: localhost:8080
User-Agent: NullMesh-Test
Connection: close
```

## Procedure

1. Send an HTTP request.
2. Receive the request in NullMesh.
3. Identify the end of the request headers.
4. Extract individual header names and values.
5. Observe the parsed headers in the server logs.

## Expected Behavior

The server should identify:

```text
Method: GET
Path: /hello
Version: HTTP/1.1
Host: localhost:8080
User-Agent: NullMesh-Test
```

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates how raw TCP data is interpreted as structured HTTP request information.

---

# Experiment 15: HTTP Request Body Handling

## Objective

Understand how Content-Length helps the server determine the size of an HTTP request body.

## Example Request

```http
POST /echo HTTP/1.1
Host: localhost:8080
Content-Length: 5

Hello
```

## Procedure

1. Send a POST request containing a body.
2. Receive the request headers.
3. Extract Content-Length.
4. Receive the body bytes.
5. Verify that the complete body has been received.

## Expected Behavior

The server should receive exactly five body bytes:

```text
Hello
```

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates how an HTTP server separates headers from the request body and uses Content-Length to determine how much body data to receive.

---

# Experiment 16: HTTP Status Code Handling

## Objective

Understand how HTTP status codes communicate the result of a request.

## Test Cases

| Request | Expected Status |
|---|---|
| GET `/` | 200 OK |
| GET `/hello` | 200 OK |
| GET `/unknown` | 404 Not Found |
| Unsupported method | 405 Method Not Allowed |
| POST `/submit` | 201 Created |

## Procedure

1. Start the server.
2. Send each test request.
3. Observe the returned HTTP status.
4. Compare the actual result with the expected result.

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates how HTTP status codes communicate request-processing results to clients.

---

# Experiment 17: Handling Multiple Sequential HTTP Clients

## Objective

Verify that the HTTP server continues running and can handle multiple clients one after another.

## Procedure

1. Start the server.
2. Send a GET request from the first client.
3. Close the first connection.
4. Send a request from a second client.
5. Repeat with additional clients.
6. Observe whether the server continues accepting connections.

## Expected Behavior

- The first client receives its response.
- The first connection is closed.
- The server accepts the next client.
- The process continues without restarting the server.

**Important:** Sequential handling means clients are processed one after another, not simultaneously.

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment verifies persistent server operation and sequential client handling.

---

# Experiment 18: Unknown Route Handling

## Objective

Understand how the server responds when a requested route does not exist.

## Test Request

```text
GET /unknown
```

## Procedure

1. Start the server.
2. Request an unknown URL.
3. Observe the returned status code and response.

## Expected Behavior

```text
404 Not Found
```

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment demonstrates basic HTTP routing and error responses.

---

# Experiment 19: Malformed and Oversized Requests

## Objective

Test how the server handles invalid requests and requests that exceed configured size limits.

## Test Cases

- Invalid request line.
- Missing required HTTP/1.1 Host header.
- Malformed headers.
- Request body exceeding the configured limit.
- Request headers exceeding the configured limit.

## Expected Behavior

The server should reject invalid or oversized requests with an appropriate HTTP error response instead of processing them as valid requests.

## Actual Observations

**Status: Pending local verification.**

## Conclusion

This experiment evaluates basic HTTP input validation and request-size protection.

---

# Stage 2 Experiment Summary

| Experiment | Area | Status |
|---|---|---|
| 11 | Browser communication | Pending verification |
| 12 | GET request handling | Pending verification |
| 13 | POST request handling | Pending verification |
| 14 | Header parsing | Pending verification |
| 15 | Request body handling | Pending verification |
| 16 | HTTP status codes | Pending verification |
| 17 | Sequential clients | Pending verification |
| 18 | Unknown route handling | Pending verification |
| 19 | Malformed and oversized requests | Pending verification |

**Note:** These are planned verification records. Update each result only after performing the corresponding experiment.

## 2. Client Terminal

The Python client successfully connected to NullMesh, sent a message, and received the server response.

![NullMesh TCP Client Test](screenshots/stage-1-client-test.png)
