#include "threaded_engine.h"
#include <iostream>

ThreadedEngine::ThreadedEngine() {
}

ThreadedEngine::~ThreadedEngine() {
    stop();
}

void ThreadedEngine::start() {
    if (running.load()) {
        return;  // Already running
    }
    
    running.store(true);
    should_stop.store(false);
    matching_thread = std::thread(&ThreadedEngine::matching_loop, this);
}

void ThreadedEngine::stop() {
    if (!running.load()) {
        return;  // Not running
    }
    
    should_stop.store(true);
    queue_cv.notify_one();
    
    if (matching_thread.joinable()) {
        matching_thread.join();
    }
    
    running.store(false);
}

void ThreadedEngine::submit_order(const Order& order) {
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        order_queue.push(order);
    }
    queue_cv.notify_one();
}

void ThreadedEngine::matching_loop() {
    while (!should_stop.load() || !order_queue.empty()) {
        Order order;
        
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            
            // Wait for order or stop signal
            queue_cv.wait(lock, [this] {
                return !order_queue.empty() || should_stop.load();
            });
            
            if (order_queue.empty()) {
                // Notify completion waiters before checking should_stop
                completion_cv.notify_all();
                if (should_stop.load()) {
                    break;
                }
                continue;
            }
            
            order = order_queue.front();
            order_queue.pop();
        }
        
        // Process order outside of lock
        std::vector<ExecutionReport> reports = engine.process_order(order);
        
        {
            std::lock_guard<std::mutex> lock(reports_mutex);
            all_reports.insert(all_reports.end(), reports.begin(), reports.end());
        }
    }
}

void ThreadedEngine::wait_for_completion() {
    std::unique_lock<std::mutex> lock(queue_mutex);
    
    completion_cv.wait(lock, [this] {
        return order_queue.empty();
    });
}

std::vector<ExecutionReport> ThreadedEngine::get_execution_reports() {
    std::lock_guard<std::mutex> lock(reports_mutex);
    return all_reports;
}
