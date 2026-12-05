#include "order_book.hpp"
#include <cassert>
#include <iostream>

int main() {
    OrderBook book;
    std::vector<Fill> fills; // Reuse this buffer
    
    book.add(1, Side::Buy, 100, 50, fills);
    book.add(2, Side::Sell, 105, 100, fills);
    
    assert(book.best_bid() == 100);
    assert(book.best_ask() == 105);
    
    fills.clear();
    book.add(3, Side::Buy, 105, 60, fills);
    assert(fills.size() == 1);
    assert(fills[0].resting_id == 2);
    assert(fills[0].qty == 60);
    assert(book.best_ask() == 105);
    
    assert(book.cancel(1) == true);
    assert(book.best_bid() == 0);
    assert(book.cancel(99) == false);
    
    std::cout << "All order book tests passed!\n";
    return 0;
}
