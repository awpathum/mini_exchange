#include "matching_engine.h"
#include <algorithm>

std::vector<ExecutionReport> MatchingEngine::process_order(Order market_order) {
    std::vector<ExecutionReport> reports;
    
    if (market_order.side == OrderSide::BUY) {
        reports = match_buy_order(market_order);
    } else {
        reports = match_sell_order(market_order);
    }
    
    return reports;
}

std::vector<ExecutionReport> MatchingEngine::match_buy_order(Order& market_buy) {
    std::vector<ExecutionReport> reports;
    OrderBook& book = order_books[market_buy.instrument];
    
    uint32_t remaining_qty = market_buy.quantity;
    uint32_t total_filled = 0;
    uint32_t fill_price = 0;  // Track price of match
    
    // Match against sellers (asks) from best price upwards
    while (remaining_qty > 0) {
        uint32_t best_ask = book.get_best_ask_price();
        
        if (best_ask == 0) {
            // No more liquidity available
            break;
        }
        
        uint32_t available_at_ask = book.get_best_ask_quantity();
        uint32_t fill_qty = std::min(remaining_qty, available_at_ask);
        
        fill_price = best_ask;  // Remember the price where we matched
        
        // Remove from seller's side
        book.remove_quantity(OrderSide::SELL, best_ask, fill_qty);
        
        total_filled += fill_qty;
        remaining_qty -= fill_qty;
    }
    
    // Generate execution report for the buy order ONLY if something was filled
    if (total_filled > 0) {
        ExecutionStatus status = (remaining_qty == 0) 
            ? ExecutionStatus::FILLED 
            : ExecutionStatus::PARTIALLY_FILLED;
        
        reports.push_back(ExecutionReport(
            market_buy.order_id,
            market_buy.instrument,
            OrderSide::BUY,
            status,
            total_filled,
            fill_price  // Use the price where the match occurred
        ));
    }
    
    // If buy order not fully filled, add remaining to order book as limit order
    if (remaining_qty > 0) {
        market_buy.quantity = remaining_qty;
        order_books[market_buy.instrument].add_order(market_buy);
    }
    
    return reports;
}

std::vector<ExecutionReport> MatchingEngine::match_sell_order(Order& market_sell) {
    std::vector<ExecutionReport> reports;
    OrderBook& book = order_books[market_sell.instrument];
    
    uint32_t remaining_qty = market_sell.quantity;
    uint32_t total_filled = 0;
    uint32_t fill_price = 0;  // Track price of match
    
    // Match against buyers (bids) from best price downwards
    while (remaining_qty > 0) {
        uint32_t best_bid = book.get_best_bid_price();
        
        if (best_bid == 0) {
            // No more liquidity available
            break;
        }
        
        uint32_t available_at_bid = book.get_best_bid_quantity();
        uint32_t fill_qty = std::min(remaining_qty, available_at_bid);
        
        fill_price = best_bid;  // Remember the price where we matched
        
        // Remove from buyer's side
        book.remove_quantity(OrderSide::BUY, best_bid, fill_qty);
        
        total_filled += fill_qty;
        remaining_qty -= fill_qty;
    }
    
    // Generate execution report for the sell order ONLY if something was filled
    if (total_filled > 0) {
        ExecutionStatus status = (remaining_qty == 0)
            ? ExecutionStatus::FILLED
            : ExecutionStatus::PARTIALLY_FILLED;
        
        reports.push_back(ExecutionReport(
            market_sell.order_id,
            market_sell.instrument,
            OrderSide::SELL,
            status,
            total_filled,
            fill_price  // Use the price where the match occurred
        ));
    }
    
    // If sell order not fully filled, add remaining to order book as limit order
    if (remaining_qty > 0) {
        market_sell.quantity = remaining_qty;
        order_books[market_sell.instrument].add_order(market_sell);
    }
    
    return reports;
}

OrderBook& MatchingEngine::get_order_book(const std::string& instrument) {
    return order_books[instrument];
}

void MatchingEngine::clear() {
    order_books.clear();
}
