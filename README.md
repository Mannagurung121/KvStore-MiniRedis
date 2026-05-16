# KVStore — Distributed In-Memory Key-Value Store

A high-performance, distributed key-value store built in C++17, inspired by Redis internals. Supports Leader-Follower replication, thread pool, authentication system, AOF persistence, and structured logging.

## Benchmark Results

| Operation | Single Client | Parallel (8 clients) |
|-----------|--------------|----------------------|
| SET | 34,771 ops/sec | 75,978 ops/sec |
| GET | 44,880 ops/sec | 75,978 ops/sec |
| DEL | 38,635 ops/sec | 75,978 ops/sec |

## Features

- **In-Memory Storage** — O(1) GET/SET using `std::unordered_map`
- **TCP Server** — Custom protocol over raw POSIX sockets
- **Thread Pool** — Fixed 6-thread pool with `std::condition_variable`
- **Persistence** — Append-Only File (AOF) — data survives restarts
- **Structured Logging** — Per-client logs with timestamps
- **Replication** — Leader-Follower architecture for high availability
- **Authentication System** — Users can create accounts and securely log in
- **User Database** — Persistent credential storage using `users.db`
- **Benchmarks** — 75,000+ ops/sec under parallel load

## Architecture

```text
Client
  |
  v
Leader (port 8080)
  |  TCP Server + Thread Pool
  |  KVStore (unordered_map)
  |  Authentication Layer
  |  AOF Persistence
  |
  v (replication)
Follower (port 8081)
  |  KVStore (mirror copy)
  |  AOF Persistence
```

## Authentication Flow

```text
1. Client connects
2. User can REGISTER a new account
3. User LOGINs using credentials
4. Credentials stored in users.db
5. Authenticated users can execute KV commands
```

Example:

```bash
REGISTER manan password123

LOGIN manan password123
```

## Commands

| Command | Example | Description |
|---------|---------|-------------|
| REGISTER | REGISTER manan pass123 | Create a new account |
| LOGIN | LOGIN manan pass123 | Authenticate user |
| SET | SET name Manan | Store a key-value pair |
| GET | GET name | Retrieve value by key |
| DEL | DEL name | Delete a key |
| EXISTS | EXISTS name | Check if key exists (1/0) |
| CLEAR | CLEAR | Delete all keys |

## Tech Stack

- **Language:** C++17
- **Networking:** POSIX Sockets
- **Concurrency:** `std::thread`, `std::mutex`, `std::condition_variable`
- **Storage:** `std::unordered_map` + AOF log file
- **Authentication:** File-based credential storage
- **Build:** CMake 3.16+

## Project Structure

```text
kvstore/
    src/
        main.cpp           — Entry point
        Kvstore.h/.cpp     — Core data store
        server.h/.cpp      — TCP server
        threadpool.h/.cpp  — Thread pool
        Persistence.h/.cpp — AOF persistence
        Logger.h/.cpp      — Structured logging
        AuthManager.h/.cpp — Authentication manager
        leader.cpp         — Replication leader
        follower.cpp       — Replication follower
        benchmark.cpp      — Performance benchmarks
    CMakeLists.txt
    README.md
```

## Build and Run

Requirements:
- CMake 3.16+
- g++ with C++17 support

```bash
git clone https://github.com/Mannagurung121/kvstore

cd kvstore

mkdir build && cd build

cmake ..

cmake --build .
```

Run single server:

```bash
./kvserver
```

Run with replication:

```bash
# Terminal 1 — start follower first
./follower

# Terminal 2 — start leader
./leader
```

Run benchmarks:

```bash
./benchmark
```

Connect and test:

```bash
nc localhost 8080

REGISTER manan pass123

LOGIN manan pass123

SET name Manan

GET name

DEL name
```

## How Replication Works

```text
Client sends: SET name Manan

1. Leader receives command
2. Leader saves to its own KVStore
3. Leader forwards command to Follower
4. Follower saves to its own KVStore

Result:
Both Leader and Follower contain:
name = Manan
```

Leader goes down?

```text
Follower still contains all replicated data
Connect to port 8081
GET name -> Manan
```

## Why I Built This

Redis powers infrastructure at companies like Microsoft, Meta, and Instagram. I built this project to understand distributed systems fundamentals at the systems-programming level — networking, concurrency, replication, persistence, authentication, and multi-client server architecture — entirely from scratch in modern C++17 without external dependencies.

## Author

Manan Singh Gurung

GitHub:
https://github.com/Mannagurung121