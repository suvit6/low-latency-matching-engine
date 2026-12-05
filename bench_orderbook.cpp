#include "order_book.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>

static inline uint64_t now_ns() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1'000'000'000ull + static_cast<uint64_t>(ts.tv_nsec);
}

int main() {
    OrderBook book;
    const size_t NUM_EVENTS = 1'000'000;
    
    std::mt19937 rng(42); 
    std::uniform_int_distribution<int> action_dist(1, 100);
    std::uniform_int_distribution<int> price_dist(-50, 50);
    std::uniform_int_distribution<int> qty_dist(1, 1000);
    
    std::vector<OrderId> live_orders;
    live_orders.reserve(NUM_EVENTS);
    
    OrderId next_id = 1;
    const Price mid_price = 10000;
    
    std::vector<uint64_t> latencies;
    latencies.reserve(NUM_EVENTS);

    // PRE-ALLOCATE the fills vector OUTSIDE the loop
    std::vector<Fill> fills;
    fills.reserve(100); 

    std::cout << "Starting benchmark for " << NUM_EVENTS << " events...\n";
    uint64_t total_time = 0;
    
    for (size_t i = 0; i < NUM_EVENTS; ++i) {
        int action = action_dist(rng);
        uint64_t start = now_ns();
        
        if (action <= 50) {
            Side side = (action % 2 == 0) ? Side::Buy : Side::Sell;
            Price price = mid_price + price_dist(rng);
            Qty qty = qty_dist(rng);
            book.add(next_id, side, price, qty, fills); // Pass fills
            live_orders.push_back(next_id);
            next_id++;
        } else if (action <= 80 && !live_orders.empty()) {
            int idx = action_dist(rng) % live_orders.size();
            OrderId cancel_id = live_orders[idx];
            bool success = book.cancel(cancel_id);
            if (success) {
                live_orders[idx] = live_orders.back();
                live_orders.pop_back();
            }
        } else {
            Side side = (action % 2 == 0) ? Side::Buy : Side::Sell;
            Price price = (side == Side::Buy) ? mid_price + 100 : mid_price - 100;
            Qty qty = qty_dist(rng);
            book.add(next_id, side, price, qty, fills); // Pass fills
            next_id++;
        }
        
        uint64_t end = now_ns();
        latencies.push_back(end - start);
        total_time += (end - start);
        
        // CLEAR the vector for the next iteration, keeping the allocated capacity
        fills.clear(); 
    }

    std::sort(latencies.begin(), latencies.end());
    uint64_t p50 = latencies[NUM_EVENTS / 2];
    uint64_t p99 = latencies[NUM_EVENTS * 99 / 100];
    uint64_t p999 = latencies[NUM_EVENTS * 999 / 1000];
    uint64_t pMax = latencies.back();
    double ops_per_sec = NUM_EVENTS / (total_time / 1e9);

    std::cout << "----------------------------------------\n";
    std::cout << "Throughput: " << ops_per_sec / 1e6 << " M ops/sec\n";
    std::cout << "Latency p50:  " << p50 << " ns\n";
    std::cout << "Latency p99:  " << p99 << " ns\n";
    std::cout << "Latency p999: " << p999 << " ns\n";
    std::cout << "Latency max:  " << pMax << " ns\n";
    std::cout << "----------------------------------------\n";

    return 0;
}
