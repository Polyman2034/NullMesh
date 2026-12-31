# NullMesh — Testing

This document describes the testing procedures used to verify the functionality and behavior of the NullMesh TCP and HTTP server.

Testing is performed using Python socket connections, HTTP requests, and a web browser.

---

## 1. Testing Environment

### Requirements

- C++17 compatible compiler.
- CMake 3.20 or later.
- Python 3.
- Windows or Linux operating system.
- Two terminal windows for server and client testing.

### Build the Project

From the project root directory:

```bash
cmake -S . -B build
cmake --build build
```

### Run the Server

**Windows:**

```cmd
.\build\Debug\NullMesh.exe
```

**Linux:**

```bash
./build/NullMesh
```

The server listens on port `8080` by default.

Keep the server terminal running while performing the tests.

---

## 2. Stage 1 — TCP Server Tests

These tests verify basic TCP communication and the server's ability to handle client connections.

### Test 1: Basic TCP Communication

**Objective:** Verify that a client can connect to the server, send a message, and receive a response.

**Windows:**

```cmd
py -c "import socket; s=socket.create_connection(('127.0.0.1',8080)); s.sendall(b'Hello NullMesh!\n'); print(s.recv(1024).decode()); s.close()"
```

**Linux:**

```bash
python3 -c "import socket; s=socket.create_connection(('127.0.0.1',8080)); s.sendall(b'Hello NullMesh!\n'); print(s.recv(1024).decode()); s.close()"
```

**Expected behavior:**
- Client establishes a TCP connection.
- Server receives the message.
- Server sends a response.
- Client displays the response.

### Test 2: Multiple Messages from One Client

**Objective:** Verify that one client can exchange multiple messages over the same TCP connection.

```python
import socket

client = socket.create_connection(("127.0.0.1", 8080))

for message in ["First message", "Second message", "Third message"]:
    client.sendall((message + "\n").encode())
    response = client.recv(1024)
    print(response.decode())

client.close()
```

**Expected behavior:**
- The connection remains open while messages are exchanged.
- Each newline-terminated message is processed separately.
- The client receives a response for each message.

### Test 3: Multiple Sequential Clients

**Objective:** Verify that the server can accept new client connections after previous clients disconnect.

**Procedure:**
1. Start the server.
2. Connect a client and send a message.
3. Close the client connection.
4. Connect another client.
5. Repeat the communication.

**Expected behavior:**
- The server continues running after a client disconnects.
- New clients can connect and communicate.
- The listening socket remains available.

### Test 4: Client Disconnection

**Objective:** Verify that the server handles client disconnections gracefully.

**Procedure:**
1. Connect a client.
2. Exchange a message.
3. Close the client connection.
4. Observe the server behavior.
5. Connect another client.

**Expected behavior:**
- The server detects the client disconnection.
- The disconnected client socket is handled appropriately.
- The server continues accepting connections.

---

## 3. Stage 2 — HTTP Server Tests

These tests verify HTTP request parsing, routing, response generation, and GET/POST handling.

### Test 5: Homepage Route

**Objective:** Verify that the server handles a GET request to the root route.

**Request:**

```http
GET / HTTP/1.1
Host: localhost
```

**Browser URL:**

```text
http://localhost:8080/
```

**Expected behavior:**
- Server recognizes the GET method.
- Server matches the root route.
- Server returns `200 OK`.

### Test 6: Hello Route

**Objective:** Verify that a GET request to `/hello` returns the expected response.

**Browser URL:**

```text
http://localhost:8080/hello
```

**Expected behavior:**
- Server recognizes the `/hello` route.
- Server returns `200 OK`.
- Response contains the configured hello message.

### Test 7: Unknown Route

**Objective:** Verify that the server handles requests to undefined routes.

**Browser URL:**

```text
http://localhost:8080/unknown
```

**Expected behavior:**
- Server fails to find a matching route.
- Server returns `404 Not Found`.

### Test 8: POST Echo Route

**Objective:** Verify that the server reads a POST request body and returns its contents.

**Windows:**

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Linux:**

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Expected behavior:**
- Server recognizes the POST method.
- Server reads the request body using `Content-Length`.
- Server returns the received body.

### Test 9: POST Submit Route

**Objective:** Verify that the server handles submitted data.

**Windows:**

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Linux:**

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Expected behavior:**
- Server receives the POST request.
- Server processes the request body.
- Server returns `201 Created`.

---

## 4. Additional HTTP Protocol Tests

These tests help verify protocol handling and error conditions.

| Test | Description |
|---|---|
| HTTP/1.0 request | Verify HTTP/1.0 request parsing. |
| HTTP/1.1 request | Verify HTTP/1.1 parsing and Host header handling. |
| Missing Host header | Verify handling of an invalid HTTP/1.1 request. |
| Unsupported method | Verify appropriate method error response. |
| Missing Content-Length | Verify handling of POST requests without the required body length. |
| Invalid Content-Length | Verify handling of malformed length values. |
| Oversized headers | Verify header-size limits. |
| Oversized body | Verify request-body size limits. |
| Transfer-Encoding | Verify rejection of unsupported transfer encoding. |
| Multiple requests | Verify the one-request-per-connection behavior. |

---

## 5. Cross-Platform Testing

NullMesh is designed to support both Windows and Linux.

| Platform | Build System | Socket API |
|---|---|---|
| Windows | CMake | Winsock |
| Linux | CMake | POSIX sockets |

Where possible, repeat the core TCP and HTTP tests on both platforms.

The purpose is to verify that platform-specific socket handling does not change the expected server behavior.

---

## 6. Testing Scope

The current testing covers:

- TCP client-server communication.
- Multiple messages over a single connection.
- Multiple sequential client connections.
- Graceful client disconnection.
- HTTP GET and POST requests.
- Request parsing and response generation.
- Route handling and HTTP status codes.
- Basic malformed and oversized request handling.
- Cross-platform compatibility (Windows and Linux).

---

## 7. Future Testing Improvements

- Automated TCP and HTTP tests.
- Concurrent-client testing.
- Performance and stress testing.
- Connection timeout testing.
- Continuous integration testing.

---

**Testing Philosophy**

Every feature should be tested against its expected behavior.

**Learn. Build. Experiment. Improve.**
