#ifndef ORDER_BOOK_H
#define ORDER_BOOK_H

#include "order.h"
#include <map>
#include <deque>
#include <vector>
#include <cstdint>

// Manages buy and sell orders for a single instrument
// Uses price-time priority: std::map<price, std::deque<Order>>
// - Bids: prices in descending order (best bid first)
// - Asks: prices in ascending order (best ask first)
class OrderBook {
private:
    // Bid levels: price -> time-ordered queue of orders
    // std::map sorts keys; we use rbegin() to get best bid (highest price)
    std::map<uint32_t, std::deque<Order>> bids;
    
    // Ask levels: price -> time-ordered queue of orders
    // std::map sorts keys; we use begin() to get best ask (lowest price)
    std::map<uint32_t, std::deque<Order>> asks;

public:
    OrderBook() = default;
    ~OrderBook() = default;
    
    // Add an order to the appropriate side
    void add_order(const Order& order);
    
    // Remove specified quantity from a price level on the given side
    // Returns actual quantity removed (may be less than requested)
    uint32_t remove_quantity(OrderSide side, uint32_t price, uint32_t qty);
    
    // Get best bid price (highest price with orders), or 0 if no bids
    uint32_t get_best_bid_price() const;
    
    // Get best ask price (lowest price with orders), or 0 if no asks
    uint32_t get_best_ask_price() const;
    
    // Get quantity available at best bid price
    uint32_t get_best_bid_quantity() const;
    
    // Get quantity available at best ask price
    uint32_t get_best_ask_quantity() const;
    
    // Remove all orders (for cleanup)
    void clear();
    
    // Get total bid depth at top N price levels (for debugging)
    uint32_t get_bid_depth() const { return bids.size(); }
    
    // Get total ask depth at top N price levels (for debugging)
    uint32_t get_ask_depth() const { return asks.size(); }
    
    // Internal access for testing
    const std::map<uint32_t, std::deque<Order>>& get_bids() const { return bids; }
    const std::map<uint32_t, std::deque<Order>>& get_asks() const { return asks; }
};

#endif // ORDER_BOOK_H
