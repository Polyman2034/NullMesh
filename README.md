# NullMesh

**A from-scratch TCP and HTTP server built in C++ to explore network programming, systems engineering, and how web servers work internally.**

NullMesh focuses on implementing networking fundamentals using operating-system socket APIs instead of relying on high-level networking frameworks.

## Project Overview

**Language:** C++17  
**Build System:** CMake  
**Networking:** TCP / HTTP  
**Platforms:** Windows and Linux  
**Default Port:** `8080`

The goal is to understand how servers work internally by building each layer from the ground up.

## Development Progress

### Stage 1 — TCP Server

**Status: Implemented**

Built the foundational TCP server using operating-system socket APIs.

**Features:**
- TCP socket creation and configuration.
- Binding and listening on a port.
- Accepting client connections.
- Receiving and sending data.
- Persistent server operation.
- Multiple messages from a client.
- Multiple sequential client connections.
- Graceful client disconnection.
- Basic error handling and message-size protection.
- Graceful shutdown using Ctrl+C.
- Cross-platform socket handling for Windows and Linux.

### Stage 2 — HTTP Server

**Status: Implemented**

Built an HTTP server on top of the TCP socket infrastructure.

**Features:**
- HTTP request parsing.
- HTTP request-line and header parsing.
- GET and POST method support.
- Request body handling using `Content-Length`.
- HTTP response generation.
- HTTP status codes and response headers.
- Handling malformed and oversized requests.
- Multiple sequential client connections.
- Basic URL path handling.

**Available Routes:**

| Method | Endpoint | Description |
|---|---|---|
| GET | `/` | Displays the homepage. |
| GET | `/hello` | Returns a hello message. |
| POST | `/echo` | Returns the submitted request body. |
| POST | `/submit` | Accepts submitted data and returns `201 Created`. |

**Supported HTTP Versions:** HTTP/1.0 and HTTP/1.1.

## Planned Development

### Stage 3 — Advanced HTTP Server

**Status: Planned**

Improve the server's architecture and ability to handle multiple clients efficiently.

**Planned features:**
- Concurrent client handling.
- Multithreading and/or event-driven architecture.
- Non-blocking socket operations.
- Connection management.
- Thread safety and shared resource management.
- Performance and stress testing.

## Getting Started

### Requirements

- C++17 compatible compiler.
- CMake 3.20 or newer.
- Git.

### 1. Clone the Repository

```bash
git clone https://github.com/Polyman2034/NullMesh.git
cd NullMesh
```

### 2. Configure the Project

```bash
cmake -S . -B build
```

### 3. Build

```bash
cmake --build build
```

### 4. Run the Server

**Windows:**

```powershell
.\build\Debug\NullMesh.exe
```

**Linux:**

```bash
./build/NullMesh
```

The server listens on port `8080`.

## Testing

Once the server is running, use a browser or terminal to test the HTTP endpoints.

### GET Requests

Open these URLs in your browser:

```text
http://localhost:8080/
http://localhost:8080/hello
http://localhost:8080/unknown
```

The unknown route should return `404 Not Found`.

### POST Requests

**Test the `/echo` endpoint:**

```bash
curl -X POST http://localhost:8080/echo -d "Hello NullMesh!"
```

Expected response:

```text
Hello NullMesh!
```

**Test the `/submit` endpoint:**

```bash
curl -X POST http://localhost:8080/submit -d "Name=NullMesh&Type=HTTP"
```

Expected status:

```text
201 Created
```

## Current Limitations

NullMesh is an educational systems programming project, not a production-ready web server.

Current limitations include:

- One HTTP request is handled per connection.
- Connections are closed after the response.
- Clients are handled sequentially, not concurrently.
- HTTP request bodies use `Content-Length`; chunked transfer encoding is not supported.
- HTTPS/TLS is not implemented.
- No authentication or persistent application storage.

These areas provide opportunities for future development.

## Project Structure

```text
NullMesh/
├── src/
│   └── main.cpp
├── include/
├── tests/
├── docs/
│   ├── architecture.md
│   ├── experiments.md
│   └── learning-notes.md
├── CMakeLists.txt
├── README.md
├── .gitignore
└── LICENSE
```

## Engineering Objectives

Through this project, I aim to:

- Understand TCP communication and socket programming.
- Learn how HTTP works internally.
- Implement request parsing and response generation.
- Understand client connection management.
- Explore concurrency and server architecture.
- Develop cross-platform systems programming skills.
- Measure and improve server reliability and performance.

## Learning Approach

**WHY → HOW → CODE**

Understand the problem, study how the underlying system solves it, and implement the solution from scratch.

---

<p align="center">
  <strong>Learn. Build. Experiment. Improve.</strong> 🚀
</p>
