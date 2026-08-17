# Concurrent STOMP Messaging Platform

A high-performance client-server messaging system implementing a STOMP-based event reporting protocol. The project features a concurrent **Java Server** supporting two distinct concurrency architectures—**Thread-Per-Client** (Blocking I/O) and **Reactor** (Non-Blocking Multiplexed I/O)—and a multithreaded **C++ Client** utilizing TCP sockets.

[![CI Build and Test](https://github.com/ChenElk/Emergency-STOMP-Messaging-Platform/actions/workflows/ci.yml/badge.svg)](https://github.com/ChenElk/Emergency-STOMP-Messaging-Platform/actions/workflows/ci.yml)
![Java](https://img.shields.io/badge/Java-21-orange.svg)
![C++](https://img.shields.io/badge/C%2B%2B-11-blue.svg)
![Protocol](https://img.shields.io/badge/Protocol-STOMP%201.2-green.svg)
![Build](https://img.shields.io/badge/Build-Maven%20%7C%20Make-brightgreen.svg)

---

## Technical Highlights

- **Dual Concurrency Models:** Java server architecture that can switch between a blocking Thread-Per-Client model and a reactive, non-blocking Selector-based Reactor model.
- **Multithreaded C++ Client:** Coordinates a main user-interaction thread and an asynchronous socket listener thread using thread synchronization primitives.
- **Custom STOMP implementation:** Encodes/decodes STOMP 1.2 frames (CONNECT, SUBSCRIBE, UNSUBSCRIBE, SEND, MESSAGE, RECEIPT, ERROR).
- **Deadlock-Free State Machine:** Designed and implemented synchronized client-server logout flows using C++ condition variables to coordinate asynchronous threads.
- **Automated Verification:** Fully integrated with GitHub Actions CI, compiling code and running JUnit 5 tests on every pull request.

---

## System Architecture

The following diagram illustrates the interaction between the C++ Client threads and the Java Server concurrency layers over TCP/STOMP.

```mermaid
graph TD
    subgraph C++ Client
        UI[User Input Thread] -- Stdin commands --> Proto[StompProtocol]
        SocketTx[TCP Socket Out]
        Proto -- Serialize STOMP --> SocketTx
        
        SocketRx[TCP Socket In]
        Listener[Socket Loop Thread] -- Read Bytes --> DecodeC[StompProtocol]
        SocketRx -- Bytes --> Listener
        
        Proto -- Wait on cv --> Sync[receiptMutex / receiptCondition]
        DecodeC -- Notify cv --> Sync
    end

    subgraph Java STOMP Server
        TCPPort[TCP Port 7777]
        
        subgraph Concurrency Exec. Modes
            TPC[Thread-Per-Client Mode] -- Spawn Thread per connection --> BlockingHandler[Blocking Connection Handler]
            React[Reactor Mode] -- Multiplexes channels via Selector --> NonBlockingHandler[Non-Blocking Handler]
        end
        
        TCPPort --> TPC
        TCPPort --> React
        
        BlockingHandler -- Process Frame --> StompProto[Stomp Server Protocol]
        NonBlockingHandler -- Process Frame --> StompProto
        
        StompProto -- Read/Write --> Registry[Connections Registry & Channel Subscriptions]
    end
    
    SocketTx -- STOMP Frame over TCP --> TCPPort
    TCPPort -- STOMP Frame over TCP --> SocketRx
```

---

## Server Concurrency Models

Implementing and contrasting blocking and non-blocking networking models highlights core systems programming trade-offs.

### 1. Thread-Per-Client (TPC)
- **Implementation:** [`BaseServer.java`](server/src/main/java/bgu/spl/net/srv/BaseServer.java) listens on a blocking `ServerSocket`. For each accepted connection, it instantiates a `BlockingConnectionHandler` and spawns a new OS thread.
- **I/O Model:** Blocking I/O. The thread blocks on socket read operations (`InputStream.read()`) until data becomes available.
- **Trade-off:** Minimal design complexity and low overhead for small workloads. However, it scales poorly under high volumes of concurrent connections due to thread context switching overhead and memory footprint (thread stack sizes).

### 2. Reactor Pattern
- **Implementation:** [`Reactor.java`](server/src/main/java/bgu/spl/net/srv/Reactor.java) utilizes Java NIO `ServerSocketChannel`, `SocketChannel`, and `Selector` to manage socket events within a single selection thread.
- **I/O Model:** Non-Blocking, Multiplexed I/O. A thread pool [`ActorThreadPool.java`](server/src/main/java/bgu/spl/net/srv/ActorThreadPool.java) handles the parsing and business logic processing, freeing up the Selector thread to handle raw network read/write events.
- **Trade-off:** High structural complexity, but vastly superior scaling. It handles thousands of concurrent clients with a fixed number of threads, avoiding thread exhaustion.

---

## C++ Client Design & Thread Synchronization

The C++ client [`StompClient.cpp`](client/src/StompClient.cpp) decouples keyboard input processing from network socket reception:
- **Main Thread:** Runs `StompProtocol::run()`, reading console commands, parsing them, serializing them into STOMP frames, and sending them over the socket.
- **Socket Loop Thread:** Runs `StompProtocol::socketLoop()`, blocking on incoming socket bytes, reconstructing STOMP frames, and processing them.

### Deadlock-Free Logout Synchronization

A classic concurrency challenge occurs when the client requests a logout. Since the user input thread needs to wait for the server to acknowledge the logout before shutting down, the threads must coordinate:

1. The **User Thread** increments the receipt counter, associates the receipt ID with a `LOGOUT` action, sends a `DISCONNECT` frame to the server, and blocks using a condition variable:
   ```cpp
   unique_lock<mutex> lock(receiptMutex);
   receiptCondition.wait(lock, [this]() { return receiptProcessed; });
   ```
2. The **Socket Thread** reads incoming frames. When it receives a `RECEIPT` matching the logout receipt ID:
   ```cpp
   receiptProcessed = true;
   receiptCondition.notify_one();
   ```
3. To prevent race conditions where the Socket Thread runs the cleanup `reset()` routine and resets `receiptProcessed` back to `false` before the User Thread can wake up and check it, the Socket Thread skips cleanup and immediately terminates:
   ```cpp
   if (!shouldTerminate) { reset(); } // Clean logout leaves reset to the main thread
   ```
4. The **User Thread** wakes up, joins the terminating Socket Thread cleanly, and performs the final cleanup.

---

## STOMP Protocol Specification

The system uses a custom text-based protocol compliant with the **STOMP 1.2** specification. Frames consist of a command, headers (key-value pairs), a blank line, an optional body, and are terminated by a null character (`\u0000`).

### Example Frames

#### 1. CONNECT (Client to Server)
```http
CONNECT
accept-version:1.2
host:stomp.cs.bgu.ac.il
login:alice
passcode:secret

^@
```

#### 2. SUBSCRIBE (Client to Server)
```http
SUBSCRIBE
destination:/police
id:1
receipt:7

^@
```

#### 3. MESSAGE (Server to Client)
```http
MESSAGE
subscription:1
message-id:42
destination:/police

user:bob
city:Raccoon City
event name:Burglary
date time:1734939900
general information:
active:true
forces_arrival_at_scene:true
description:
Suspect broke into a residence through a back window.
^@
```

---

## Project Structure

```text
.
├── .github/workflows/
│   └── ci.yml             # GitHub Actions CI Configuration
├── client/
│   ├── include/           # C++ Headers (including json.hpp parser)
│   ├── src/               # C++ Source Code (ConnectionHandler, Protocol, Event)
│   ├── data/              # Sample JSON emergency event data
│   ├── makefile           # C++ build system script
│   └── integration_test.sh# Client-server validation script
├── server/
│   ├── pom.xml            # Maven project build configuration
│   └── src/
│       ├── main/java/     # STOMP server implementation (TPC and Reactor)
│       └── test/java/     # JUnit 5 tests (Frame parsing & EncoderDecoder)
├── run_server.sh          # Linux launcher wrapper script
├── .gitignore
└── README.md
```

---

## Build & Run Instructions

### Prerequisites
- **Java SE Development Kit (JDK) 8 or higher**
- **Apache Maven**
- **g++ Compiler (C++11 compatible)**
- **GNU Make**
- **Boost C++ Libraries (Boost.Asio)**

In Ubuntu/WSL, install requirements with:
```bash
sudo apt-get update
sudo apt-get install -y default-jdk maven build-essential libboost-dev
```

### 1. Build and Run the Java Server
Navigate to the `server` directory and build the project:
```bash
cd server
mvn clean package
```

Run the server using the helper script `run_server.sh` from the repository root:
- **Thread-Per-Client mode (Port 7777):**
  ```bash
  ./run_server.sh 7777 tpc
  ```
- **Reactor mode (Port 7777):**
  ```bash
  ./run_server.sh 7777 reactor
  ```

Alternatively, invoke Maven directly:
```bash
java -cp server/target/classes bgu.spl.net.impl.stomp.StompServer 7777 tpc
```

### 2. Build and Run the C++ Client
Navigate to the `client` directory and compile the client:
```bash
cd client
make
```
This automatically creates the `bin/` directory, compiles the object files, and links them into `bin/StompEMIClient`.

To launch the interactive client:
```bash
./bin/StompEMIClient
```

### 3. Running Automated Tests
- **Unit Tests (Java):**
  To run JUnit 5 tests in the server:
  ```bash
  cd server
  mvn test
  ```
- **Integration Test (C++ & Java):**
  Start the server in a terminal window, then run the automated client script:
  ```bash
  ./client/integration_test.sh
  ```
  This script spawns two concurrent clients, simulates events transmission and recording, and verifies that `summary.txt` is compiled and sorted properly.

---

## Academic Context

This project was developed as part of the *Systems Programming* course at Ben-Gurion University of the Negev. The networking server framework and JSON parsing header were provided as a skeleton, while the STOMP messaging protocol logic, concurrent message routing, event reporting flow, client-side thread synchronization, and build setups were implemented as student core work.
