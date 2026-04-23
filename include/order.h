#ifndef ORDER_H
#define ORDER_H

#include <cstdint>
#include <string>
#include <chrono>

// Order side (Buy/Sell)
enum class OrderSide {
    BUY  = 0,
    SELL = 1
};

// Execution status for filled orders
enum class ExecutionStatus {
    FILLED,           // Order fully matched
    PARTIALLY_FILLED, // Order partially matched
    REJECTED          // Order could not be matched (no liquidity)
};

// Represents a single market order in the system
struct Order {
    uint64_t order_id;              // Unique order identifier
    std::string instrument;         // Flower type (e.g., "ROSE", "TULIP")
    OrderSide side;                 // BUY or SELL
    uint32_t quantity;              // Quantity of flowers
    uint32_t price;                 // Price per unit (stored as integer, e.g., 500 = $5.00)
    uint64_t timestamp_ns;          // Nanosecond timestamp for FIFO ordering
    
    Order() = default;
    
    Order(uint64_t oid, const std::string& instr, OrderSide s, 
          uint32_t qty, uint32_t px)
        : order_id(oid), instrument(instr), side(s), 
          quantity(qty), price(px)
    {
        // Capture current time in nanoseconds
        auto now = std::chrono::high_resolution_clock::now();
        timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now.time_since_epoch()).count();
    }
};

#endif // ORDER_H
