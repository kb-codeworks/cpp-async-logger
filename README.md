# cpp-async-logger

A C++17 bounded asynchronous logger for ostream sinks.

## Build and test

Prerequisites: CMake 3.20+, a C++17 compiler, and a POSIX/Linux environment where applicable.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

`./build/logger_test` checks concurrent producers, draining and rejection after close.

## Design

A single consumer serializes writes. The queue blocks producers at capacity, close drains pending lines, and a sink failure stops acceptance. The caller owns the stream and must keep it alive until the logger is destroyed; no other writer should use it concurrently.

## Development status

Independent, AI-assisted portfolio project prepared with ChatGPT for kb-codeworks. It is a demonstration, not a claim of prior commercial deployment. Review before production use.
