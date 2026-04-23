#ifndef EXECUTION_REPORT_H
#define EXECUTION_REPORT_H

#include <cstdint>
#include <string>
#include "order.h"

// Report generated for each executed trade
struct ExecutionReport {
    uint64_t order_id;              // Original order ID
    std::string instrument;         // Flower type
    OrderSide side;                 // BUY or SELL
    ExecutionStatus exec_status;    // FILLED, PARTIALLY_FILLED, REJECTED
    uint32_t filled_quantity;       // Quantity actually filled
    uint32_t filled_price;          // Price at which it was filled (0 if rejected)
    uint64_t timestamp_ns;          // Execution timestamp
    
    ExecutionReport()
        : order_id(0), exec_status(ExecutionStatus::REJECTED),
          filled_quantity(0), filled_price(0), timestamp_ns(0)
    {
    }
    
    ExecutionReport(uint64_t oid, const std::string& instr, OrderSide s,
                    ExecutionStatus status, uint32_t filled_qty, uint32_t filled_px)
        : order_id(oid), instrument(instr), side(s),
          exec_status(status), filled_quantity(filled_qty), 
          filled_price(filled_px)
    {
        auto now = std::chrono::high_resolution_clock::now();
        timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now.time_since_epoch()).count();
    }
};

#endif // EXECUTION_REPORT_H
