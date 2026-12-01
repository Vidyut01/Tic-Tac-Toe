# WebSocket Tic-Tac-Toe

A Tic-Tac-Toe server that uses WebSockets for communication. The server is implemented in C++ and uses the [Crow](https://github.com/CrowCpp/Crow) library for handling WebSocket connections.

## Setup

Install CMake from [cmake.org](https://cmake.org/download/). On Windows, make sure to check "Add CMake to system PATH" during installation.

## Building

```bash
cmake -B build
cmake --build build
```

Then run the server:

```bash
./build/cotr_server
```
