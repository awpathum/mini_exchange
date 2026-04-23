#include "order_book.h"
#include <algorithm>

void OrderBook::add_order(const Order& order) {
    if (order.side == OrderSide::BUY) {
        bids[order.price].push_back(order);
    } else {
        asks[order.price].push_back(order);
    }
}

uint32_t OrderBook::remove_quantity(OrderSide side, uint32_t price, uint32_t qty) {
    auto& side_map = (side == OrderSide::BUY) ? bids : asks;
    
    auto it = side_map.find(price);
    if (it == side_map.end()) {
        return 0;  // No orders at this price
    }
    
    std::deque<Order>& orders_at_price = it->second;
    uint32_t removed = 0;
    
    // Remove from front (FIFO - oldest orders first)
    while (qty > 0 && !orders_at_price.empty()) {
        Order& front_order = orders_at_price.front();
        
        if (front_order.quantity <= qty) {
            // Remove entire order
            qty -= front_order.quantity;
            removed += front_order.quantity;
            orders_at_price.pop_front();
        } else {
            // Partially remove order
            front_order.quantity -= qty;
            removed += qty;
            qty = 0;
        }
    }
    
    // Delete price level if empty
    if (orders_at_price.empty()) {
        side_map.erase(it);
    }
    
    return removed;
}

uint32_t OrderBook::get_best_bid_price() const {
    if (bids.empty()) {
        return 0;
    }
    // rbegin() gives last element (highest price for descending order)
    return bids.rbegin()->first;
}

uint32_t OrderBook::get_best_ask_price() const {
    if (asks.empty()) {
        return 0;
    }
    // begin() gives first element (lowest price for ascending order)
    return asks.begin()->first;
}

uint32_t OrderBook::get_best_bid_quantity() const {
    if (bids.empty()) {
        return 0;
    }
    const auto& best_level = bids.rbegin()->second;
    uint32_t total = 0;
    for (const auto& order : best_level) {
        total += order.quantity;
    }
    return total;
}

uint32_t OrderBook::get_best_ask_quantity() const {
    if (asks.empty()) {
        return 0;
    }
    const auto& best_level = asks.begin()->second;
    uint32_t total = 0;
    for (const auto& order : best_level) {
        total += order.quantity;
    }
    return total;
}

void OrderBook::clear() {
    bids.clear();
    asks.clear();
}
