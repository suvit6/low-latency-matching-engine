#pragma once
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <algorithm>

using Price = int64_t;
using Qty = uint64_t;
using OrderId = uint64_t;

enum class Side : uint8_t { Buy, Sell };

struct Order {
    OrderId id;
    Price   price;
    Qty     qty;
    Side    side;
    Order*  prev = nullptr;
    Order*  next = nullptr;
};

struct PriceLevel {
    Price price;
    Qty   total_qty = 0;
    Order* head = nullptr;
    Order* tail = nullptr;
};

struct Fill {
    OrderId resting_id;
    OrderId incoming_id;
    Price   price;
    Qty     qty;
};

class MemoryPool {
public:
    MemoryPool(size_t capacity);
    ~MemoryPool();
    Order* alloc();
    void free(Order* o);
private:
    Order* free_list_ = nullptr;
    Order* memory_;
};

class OrderBook {
public:
    OrderBook(size_t max_orders = 1'000'000);
    ~OrderBook();

    // CHANGED: Takes fills by reference instead of returning a vector
    void add(OrderId id, Side side, Price price, Qty qty, std::vector<Fill>& fills);
    bool cancel(OrderId id);
    Price best_bid() const;
    Price best_ask() const;

private:
    std::vector<PriceLevel> bids_;
    std::vector<PriceLevel> asks_;
    std::unordered_map<OrderId, Order*> index_;
    MemoryPool pool_;
    
    void append_order(PriceLevel& level, Order* order);
    void remove_order(PriceLevel& level, Order* order);
};
