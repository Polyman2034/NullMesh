# NullMesh — Testing

This document describes the testing procedures used to verify the functionality, reliability, and behavior of the NullMesh TCP and HTTP server.

Testing is currently performed manually using Python socket connections, HTTP requests, and a web browser.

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

**Command:**

Windows:

```cmd
py -c "import socket; s=socket.create_connection(('127.0.0.1',8080)); s.sendall(b'Hello NullMesh!\n'); print(s.recv(1024).decode()); s.close()"
```

Linux:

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

**Command:**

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
3. Close the client without shutting down the server.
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
- Server returns an HTTP response with status `200 OK`.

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

**Command:**

Windows:

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

Linux:

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/echo', data=b'Hello NullMesh!', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Expected behavior:**
- Server recognizes the POST method.
- Server reads the request body using `Content-Length`.
- Server returns the received body.

### Test 9: POST Submit Route

**Objective:** Verify that the server handles submitted data.

**Command:**

Windows:

```cmd
py -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

Linux:

```bash
python3 -c "import urllib.request; r=urllib.request.Request('http://localhost:8080/submit', data=b'Name=NullMesh&Type=HTTP', method='POST'); print(urllib.request.urlopen(r).read().decode())"
```

**Expected behavior:**
- Server receives the POST request.
- Server processes the request body.
- Server returns the configured response with status `201 Created`.

---

## 4. Additional HTTP Protocol Tests

These tests help verify protocol handling and error conditions.

| Test | What to verify |
|---|---|
| HTTP/1.0 request | Server parses an HTTP/1.0 request correctly. |
| HTTP/1.1 request | Server parses an HTTP/1.1 request and handles the Host header requirement. |
| Missing Host header | Server handles an invalid HTTP/1.1 request appropriately. |
| Unsupported method | Server returns the configured method error response. |
| Missing Content-Length | Server handles a POST request without the required body length appropriately. |
| Invalid Content-Length | Server handles malformed length values safely. |
| Oversized headers | Server enforces its configured header-size limit. |
| Oversized body | Server enforces its configured request-body limit. |
| Transfer-Encoding | Server rejects unsupported transfer encoding rather than treating the request as a normal Content-Length request. |
| Multiple requests | Verify the documented one-request-per-connection behavior. |

**Important:** Record the actual status code and server behavior for each test. Do not mark a test as passed until it has been executed.

---

## 5. Cross-Platform Testing

NullMesh is designed to support both Windows and Linux.

| Platform | Build system | Socket API |
|---|---|---|
| Windows | CMake | Winsock |
| Linux | CMake | POSIX sockets |

Where possible, repeat the core TCP and HTTP tests on both platforms.

The purpose is to verify that platform-specific socket handling does not change the expected server behavior.

---

## 6. Test Results

Use this table to record actual test execution.

| Test | Description | Result |
|---|---|---|
| 1 | Basic TCP communication | Not recorded |
| 2 | Multiple messages from one client | Not recorded |
| 3 | Multiple sequential clients | Not recorded |
| 4 | Client disconnection | Not recorded |
| 5 | Homepage route | Not recorded |
| 6 | Hello route | Not recorded |
| 7 | Unknown route | Not recorded |
| 8 | POST echo route | Not recorded |
| 9 | POST submit route | Not recorded |
| 10 | Additional HTTP protocol tests | Not recorded |
| 11 | Cross-platform testing | Not recorded |

Update each result to **Passed**, **Failed**, or **Not Tested** after executing the corresponding test.

---

## 7. Current Testing Limitations

- Testing is primarily manual.
- No formal automated test suite is currently included.
- Performance and stress testing are not yet implemented.
- Concurrent-client behavior is not part of the current sequential server implementation.
- Network behavior across different physical devices requires separate testing.

---

## 8. Future Testing Improvements

Planned improvements include:

- Automated TCP communication tests.
- Automated HTTP endpoint tests.
- Malformed request and boundary-condition tests.
- Multiple-client and concurrency tests.
- Load and stress testing.
- Connection timeout and slow-client testing.
- Cross-platform automated testing through CI.

---

**Testing Philosophy**

Every feature should be tested against its expected behavior. Test results should reflect actual observations rather than assumptions.

**Learn. Build. Experiment. Improve.**
