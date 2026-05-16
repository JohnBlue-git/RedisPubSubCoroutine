# RedisPubSubCoroutine

This project would split the Producer and Consumer into completely separate processes running from separate C++ source files, you can no longer use an in-memory queue. Instead, Redis itself becomes the communication channel between the two processes.

* Process 1 (Producer) connects to Redis and listens for system events, then publishes them to a Redis channel as JSON strings.

* Process 2 (Consumer / Varlink Service) runs independently, subscribes to that same Redis channel, and uses co_await to handle incoming JSON data before streaming it to Varlink clients.

## Project Architecture

Here is the decoupled architecture, complete with two distinct, ready-to-compile C++ source files using C++20 and Boost.Asio / Boost.Redis.

```text
producer.cpp
[ Process 1: Producer ] ──(TCP/Unix Socket)──► [ Redis Server ]
                                                     │
                                            (PUBSUB Channel)
                                                     ▼
[ Process 2: Varlink Service Consumer ] ◄────────────┘
consumer.cpp
```

## Build and Run

### Prerequisites

This project is built with CMake and C++20.

- Compiler: g++ 13+ (or any C++20-capable compiler)
- CMake: 3.24+
- OpenSSL development package
- Redis server for runtime testing

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install -y build-essential cmake libssl-dev redis-server
```

Note:

- Boost is optional as a system package.
- If local Boost (>= 1.82) is not found, CMake automatically downloads Boost source (1.85.0) via FetchContent.
- Redis server is optional as a system package.
- If `redis-server` is not found, CMake automatically downloads and builds Redis (7.2.5) as an external project.

### Configure and Build

```bash
# 1) Clean previous build
rm -rf build

# 2) Configure
cmake -S . -B build

# 3) Build
cmake --build build --parallel "$(nproc)"
```

Generated binaries:

- `build/producer`
- `build/consumer`

Generated CMake target:

- `run_redis` (starts Redis on `127.0.0.1:6379`)

### Runtime Test

1. Start Redis:

```bash
cmake --build build --target run_redis
```

2. In terminal A, run consumer:

```bash
./build/consumer
```

3. In terminal B, run producer:

```bash
./build/producer
```

4. You should see the consumer print received JSON messages every 2 seconds.
