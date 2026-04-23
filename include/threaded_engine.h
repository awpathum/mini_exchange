#ifndef THREADED_ENGINE_H
#define THREADED_ENGINE_H

#include "order.h"
#include "execution_report.h"
#include "matching_engine.h"
#include <queue>
#include <mutex>
#include <thread>
#include <vector>
#include <condition_variable>
#include <atomic>

// Thread-safe wrapper around MatchingEngine
// - Input thread: submits orders to queue
// - Matching thread: processes orders from queue
// - Collects execution reports for output
class ThreadedEngine {
private:
    MatchingEngine engine;
    std::queue<Order> order_queue;
    std::mutex queue_mutex;
    std::condition_variable queue_cv;
    std::condition_variable completion_cv;  // For signaling when queue is empty
    
    std::vector<ExecutionReport> all_reports;
    std::mutex reports_mutex;
    
    std::thread matching_thread;
    std::atomic<bool> running{false};
    std::atomic<bool> should_stop{false};
    
    // Matching loop (runs in dedicated thread)
    void matching_loop();

public:
    ThreadedEngine();
    ~ThreadedEngine();
    
    // Start the matching engine thread
    void start();
    
    // Stop the matching engine and join thread
    void stop();
    
    // Submit an order to the queue
    void submit_order(const Order& order);
    
    // Wait until all queued orders are processed
    void wait_for_completion();
    
    // Get all execution reports collected so far
    std::vector<ExecutionReport> get_execution_reports();
    
    // Check if engine is running
    bool is_running() const { return running.load(); }
    
    // Get count of orders processed
    uint64_t get_orders_processed() { return all_reports.size(); }
};

#endif // THREADED_ENGINE_H
