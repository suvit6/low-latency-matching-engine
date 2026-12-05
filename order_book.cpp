#include "order_book.hpp"
#include <iostream>

MemoryPool::MemoryPool(size_t capacity) {
    memory_ = new Order[capacity];
    for (size_t i = 0; i < capacity; ++i) {
        memory_[i].next = free_list_;
        free_list_ = &memory_[i];
    }
}

MemoryPool::~MemoryPool() { delete[] memory_; }

Order* MemoryPool::alloc() {
    if (!free_list_) return nullptr;
    Order* o = free_list_;
    free_list_ = o->next;
    return o;
}

void MemoryPool::free(Order* o) {
    o->next = free_list_;
    free_list_ = o;
}

OrderBook::OrderBook(size_t max_orders) : pool_(max_orders) {}
OrderBook::~OrderBook() {}

Price OrderBook::best_bid() const { return bids_.empty() ? 0 : bids_.front().price; }
Price OrderBook::best_ask() const { return asks_.empty() ? INT64_MAX : asks_.front().price; }

void OrderBook::append_order(PriceLevel& level, Order* order) {
    order->prev = level.tail;
    order->next = nullptr;
    if (level.tail) level.tail->next = order;
    else level.head = order;
    level.tail = order;
    level.total_qty += order->qty;
}

void OrderBook::remove_order(PriceLevel& level, Order* order) {
    if (order->prev) order->prev->next = order->next;
    else level.head = order->next;
    if (order->next) order->next->prev = order->prev;
    else level.tail = order->prev;
    level.total_qty -= order->qty;
}

// CHANGED: Now takes fills by reference
void OrderBook::add(OrderId id, Side side, Price price, Qty qty, std::vector<Fill>& fills) {
    Order* incoming = pool_.alloc();
    if (!incoming) return;
    
    incoming->id = id;
    incoming->price = price;
    incoming->qty = qty;
    incoming->side = side;
    incoming->prev = nullptr;
    incoming->next = nullptr;

    if (side == Side::Buy) {
        while (incoming->qty > 0 && !asks_.empty() && incoming->price >= asks_.front().price) {
            PriceLevel& level = asks_.front();
            Order* resting = level.head;
            Qty fill_qty = std::min(incoming->qty, resting->qty);
            
            fills.push_back({resting->id, incoming->id, level.price, fill_qty});
            
            incoming->qty -= fill_qty;
            resting->qty -= fill_qty;
            level.total_qty -= fill_qty;

            if (resting->qty == 0) {
                remove_order(level, resting);
                index_.erase(resting->id);
                pool_.free(resting);
            }
            if (level.head == nullptr) asks_.erase(asks_.begin());
        }
        if (incoming->qty > 0) {
            auto it = std::lower_bound(bids_.begin(), bids_.end(), price, 
                [](const PriceLevel& l, Price p) { return l.price > p; });
            if (it == bids_.end() || it->price != price) {
                it = bids_.insert(it, {price, 0, nullptr, nullptr});
            }
            append_order(*it, incoming);
            index_[id] = incoming;
        } else {
            pool_.free(incoming);
        }
    } else {
        while (incoming->qty > 0 && !bids_.empty() && incoming->price <= bids_.front().price) {
            PriceLevel& level = bids_.front();
            Order* resting = level.head;
            Qty fill_qty = std::min(incoming->qty, resting->qty);
            
            fills.push_back({resting->id, incoming->id, level.price, fill_qty});
            
            incoming->qty -= fill_qty;
            resting->qty -= fill_qty;
            level.total_qty -= fill_qty;

            if (resting->qty == 0) {
                remove_order(level, resting);
                index_.erase(resting->id);
                pool_.free(resting);
            }
            if (level.head == nullptr) bids_.erase(bids_.begin());
        }
        if (incoming->qty > 0) {
            auto it = std::lower_bound(asks_.begin(), asks_.end(), price, 
                [](const PriceLevel& l, Price p) { return l.price < p; });
            if (it == asks_.end() || it->price != price) {
                it = asks_.insert(it, {price, 0, nullptr, nullptr});
            }
            append_order(*it, incoming);
            index_[id] = incoming;
        } else {
            pool_.free(incoming);
        }
    }
}

bool OrderBook::cancel(OrderId id) {
    auto it = index_.find(id);
    if (it == index_.end()) return false;
    
    Order* order = it->second;
    auto& levels = (order->side == Side::Buy) ? bids_ : asks_;
    
    auto level_it = std::lower_bound(levels.begin(), levels.end(), order->price,
        [&](const PriceLevel& l, Price p) { 
            return (order->side == Side::Buy) ? l.price > p : l.price < p; 
        });
        
    if (level_it != levels.end() && level_it->price == order->price) {
        remove_order(*level_it, order);
        if (level_it->head == nullptr) levels.erase(level_it);
    }
    
    index_.erase(it);
    pool_.free(order);
    return true;
}
