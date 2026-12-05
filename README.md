# Low-Latency C++ Matching Engine

A high-performance limit order book and matching engine written in C++20, designed for low-latency trading environments.

## Architecture
- **Lock-Free SPSC Queue**: A single-producer single-consumer lock-free queue for inter-thread communication. Utilizes `std::atomic` with acquire/release memory ordering and cache-line padding to prevent false sharing.
- **Order Book**: Price-time priority matching engine. 
  - Data Structure: Flat `std::vector` for price levels (optimized for cache locality) and intrusive linked lists for O(1) order insertion/removal.
  - Matching Logic: O(1) best-bid/ask lookup, FIFO queue position.
- **Memory Management**: Custom memory pool with an intrusive free list to completely eliminate `new`/`delete` calls in the hot path.

## Benchmark Results
Benchmarks were run on an Apple Silicon (ARM64) Mac inside a Docker Ubuntu 24.04 container. 
*(Note: Latency is bounded by the 42ns clock resolution of the virtualized `CLOCK_MONOTONIC_RAW`)*.

| Version | Throughput (ops/sec) | p50 Latency | p99 Latency | p99.9 Latency | Max Latency |
|---------|----------------------|------------|-------------|---------------|-------------|
| V1 (Naive `new`/`delete`) | 8.82 M | 83 ns | 417 ns | 750 ns | 38,125 ns |
| V2 (Memory Pool) | 9.53 M | 83 ns | 375 ns | 625 ns | 45,209 ns |
| V3 (Zero-Alloc Fills) | 10.41 M | 83 ns | 375 ns | 667 ns | 30,250 ns |

## Key Optimizations
1. **Eliminated False Sharing**: Padded atomic variables to 128-byte boundaries to prevent cache invalidation between producer/consumer threads.
2. **Memory Pooling**: Replaced dynamic allocation in the hot path with a pre-allocated pool and an intrusive free list, eliminating OS-induced latency spikes.
3. **Zero-Allocation Hot Path**: Refactored the `add` function to use pre-allocated fill buffers, removing `std::vector` allocations during matching.

## Build Instructions
```bash
g++-13 -std=c++20 -O3 -march=native bench_orderbook.cpp order_book.cpp -o bench_orderbook
./bench_orderbook


