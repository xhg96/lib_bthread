# lib_bthread - Standalone Bthread Coroutine Library

A standalone M:N threading library extracted from [Apache brpc](https://github.com/apache/brpc).

## Introduction

bthread is a lightweight M:N threading library designed for high-performance concurrent applications. It provides:

- **M:N threading model**: Many user-level threads (bthreads) are multiplexed onto a smaller number of OS threads
- **Work-stealing scheduler**: Efficient load balancing across worker threads  
- **Lock-free synchronization primitives**: Mutex, condition variables, countdown events, etc.
- **Cooperative scheduling**: Bthreads yield control explicitly or during blocking operations
- **Low context-switch overhead**: Optimized assembly-based context switching

## Features

- Lightweight coroutines with configurable stack sizes
- bthread_mutex, bthread_cond, bthread_rwlock
- CountdownEvent for synchronization
- Execution queues for task scheduling
- Timer support (bthread_usleep)
- Thread-local storage for bthreads

## Requirements

- Linux (x86_64, ARM64, RISC-V, LoongArch64 supported)
- macOS (x86_64, ARM64 supported)
- CMake >= 3.10
- GCC >= 4.8 or Clang >= 3.3
- gflags library
- OpenSSL library
- protobuf library

## Building

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Build Options

- `BUILD_SHARED_LIBS`: Build shared library (default: ON)
- `BUILD_TESTS`: Build test programs (default: ON)
- `BUILD_EXAMPLES`: Build example programs (default: ON)
- `WITH_DEBUG_SYMBOLS`: Include debug symbols (default: ON)

### Install

```bash
sudo make install
```

## Project Structure

```
lib_bthread/
├── CMakeLists.txt          # Main CMake configuration
├── README.md               # This file
├── cmake/                  # CMake modules
│   └── bthread.pc.in       # pkg-config template
├── src/
│   ├── bthread/            # Core bthread implementation
│   ├── butil/              # Utility library (from brpc)
│   └── bvar/               # Variable monitoring (from brpc)
├── test/                   # Unit tests
│   ├── bthread_basic_test.cpp
│   ├── bthread_mutex_test.cpp
│   └── ...
└── examples/               # Example programs
    ├── hello_world.cpp
    └── producer_consumer.cpp
```

## Usage Example

```cpp
#include <bthread/bthread.h>
#include <iostream>

void* my_function(void* arg) {
    std::cout << "Hello from bthread!" << std::endl;
    bthread_usleep(1000000);  // Sleep 1 second
    return nullptr;
}

int main() {
    bthread_t tid;
    
    // Start a bthread
    bthread_start_background(&tid, nullptr, my_function, nullptr);
    
    // Wait for completion
    bthread_join(tid, nullptr);
    
    return 0;
}
```

## API Reference

### Thread Management

```cpp
// Create and start a bthread (background priority)
int bthread_start_background(bthread_t* tid, const bthread_attr_t* attr,
                             void* (*fn)(void*), void* arg);

// Create and start a bthread (urgent priority)
int bthread_start_urgent(bthread_t* tid, const bthread_attr_t* attr,
                         void* (*fn)(void*), void* arg);

// Wait for a bthread to finish
int bthread_join(bthread_t tid, void** retval);

// Get current bthread ID
bthread_t bthread_self();

// Yield execution
int bthread_yield();

// Sleep for microseconds
int bthread_usleep(uint64_t microseconds);
```

### Mutex

```cpp
int bthread_mutex_init(bthread_mutex_t* mutex, const bthread_mutexattr_t* attr);
int bthread_mutex_destroy(bthread_mutex_t* mutex);
int bthread_mutex_lock(bthread_mutex_t* mutex);
int bthread_mutex_unlock(bthread_mutex_t* mutex);
int bthread_mutex_trylock(bthread_mutex_t* mutex);
```

### Condition Variable

```cpp
int bthread_cond_init(bthread_cond_t* cond, const bthread_condattr_t* attr);
int bthread_cond_destroy(bthread_cond_t* cond);
int bthread_cond_wait(bthread_cond_t* cond, bthread_mutex_t* mutex);
int bthread_cond_signal(bthread_cond_t* cond);
int bthread_cond_broadcast(bthread_cond_t* cond);
```

## Running Tests

```bash
cd build
ctest --output-on-failure
```

## Acknowledgments

This library is extracted from [Apache brpc](https://github.com/apache/brpc). 
All credit goes to the original brpc authors.
