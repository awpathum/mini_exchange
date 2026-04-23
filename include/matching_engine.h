#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include "order.h"
#include "order_book.h"
#include "execution_report.h"
#include <map>
#include <vector>
#include <string>

// Core matching engine using price-time priority
// Maintains separate OrderBook per instrument
// Matches market orders against existing liquidity
class MatchingEngine {
private:
    // Map: instrument -> OrderBook
    std::map<std::string, OrderBook> order_books;
    
    // Helper to match a buy market order
    std::vector<ExecutionReport> match_buy_order(Order& market_buy);
    
    // Helper to match a sell market order
    std::vector<ExecutionReport> match_sell_order(Order& market_sell);

public:
    MatchingEngine() = default;
    ~MatchingEngine() = default;
    
    // Process a market order against current order book
    // Returns execution reports for both sides of executed trades
    std::vector<ExecutionReport> process_order(Order market_order);
    
    // Get reference to order book for an instrument (creates if not exists)
    OrderBook& get_order_book(const std::string& instrument);
    
    // Clear all order books (for testing)
    void clear();
};

#endif // MATCHING_ENGINE_H
