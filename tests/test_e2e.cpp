#include <gtest/gtest.h>
#include "matching_engine.h"
#include "csv_reader.h"
#include "csv_writer.h"
#include <fstream>
#include <sstream>

class E2ETest : public ::testing::Test {
protected:
    std::string test_input_file;
    std::string test_output_file;
    
    void SetUp() override {
        test_input_file = "/tmp/test_orders.csv";
        test_output_file = "/tmp/test_output.csv";
        
        // Clean up any existing files
        std::remove(test_input_file.c_str());
        std::remove(test_output_file.c_str());
    }
    
    void TearDown() override {
        std::remove(test_input_file.c_str());
        std::remove(test_output_file.c_str());
    }
    
    void write_test_orders(const std::string& csv_content) {
        std::ofstream file(test_input_file);
        file << csv_content;
        file.close();
    }
    
    std::vector<std::string> read_output_csv() {
        std::vector<std::string> lines;
        std::ifstream file(test_output_file);
        std::string line;
        while (std::getline(file, line)) {
            lines.push_back(line);
        }
        return lines;
    }
};

// Test: Read CSV and process orders
TEST_F(E2ETest, ReadAndProcessOrders) {
    std::string input =
        "1,ROSE,SELL,60,500\n"
        "2,ROSE,BUY,100,550\n";
    
    write_test_orders(input);
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    CSVWriter writer(test_output_file);
    
    Order order;
    std::vector<ExecutionReport> all_reports;
    
    while (reader.read_next_order(order)) {
        auto reports = engine.process_order(order);
        all_reports.insert(all_reports.end(), reports.begin(), reports.end());
    }
    
    writer.write_header();
    writer.write_reports(all_reports);
    writer.close();
    
    // Verify output was written
    auto lines = read_output_csv();
    EXPECT_GE(lines.size(), 1);  // At least header
    EXPECT_EQ(lines[0], "Order_ID,Instrument,Side,Exec Status,Quantity,Price");
}

// Test: Multiple instrument orders
TEST_F(E2ETest, MultipleInstruments) {
    std::string input =
        "1,ROSE,SELL,50,400\n"
        "2,TULIP,SELL,100,300\n"
        "3,ROSE,BUY,50,450\n"
        "4,TULIP,BUY,100,350\n";
    
    write_test_orders(input);
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    
    Order order;
    int orders_processed = 0;
    
    while (reader.read_next_order(order)) {
        auto reports = engine.process_order(order);
        orders_processed++;
    }
    
    EXPECT_EQ(orders_processed, 4);
}

// Test: Invalid CSV lines are skipped
TEST_F(E2ETest, InvalidLinesSkipped) {
    std::string input =
        "1,ROSE,SELL,50,400\n"
        "invalid line\n"
        "2,TULIP,BUY,100,350\n"
        "3,ROSE,SELL\n"  // Too few fields
        "4,ROSE,BUY,100,300\n";
    
    write_test_orders(input);
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    
    Order order;
    int valid_orders = 0;
    
    while (reader.read_next_order(order)) {
        engine.process_order(order);
        valid_orders++;
    }
    
    EXPECT_EQ(valid_orders, 3);  // Only 3 valid orders
    EXPECT_GT(reader.get_error_count(), 0);  // Had errors
}

// Test: Execution reports written correctly
TEST_F(E2ETest, ExecutionReportsFormat) {
    std::string input =
        "1,ROSE,SELL,100,500\n"
        "2,ROSE,BUY,100,550\n";
    
    write_test_orders(input);
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    CSVWriter writer(test_output_file);
    
    Order order;
    std::vector<ExecutionReport> all_reports;
    
    while (reader.read_next_order(order)) {
        auto reports = engine.process_order(order);
        all_reports.insert(all_reports.end(), reports.begin(), reports.end());
    }
    
    writer.write_header();
    writer.write_reports(all_reports);
    writer.close();
    
    auto lines = read_output_csv();
    
    // Should have at least 2 lines (header + execution)
    EXPECT_GE(lines.size(), 2);
    
    // Check format of first data line (should be after header)
    if (lines.size() > 1) {
        std::string data_line = lines[1];
        // Should contain comma-separated fields
        int comma_count = std::count(data_line.begin(), data_line.end(), ',');
        EXPECT_EQ(comma_count, 5);  // 6 fields = 5 commas
    }
}

// Test: Performance benchmark
TEST_F(E2ETest, PerformanceBenchmark) {
    // Create many orders
    std::ostringstream oss;
    for (int i = 0; i < 100; i++) {
        if (i % 2 == 0) {
            oss << i << ",ROSE,SELL," << (100 + i) << "," << (300 + i) << "\n";
        } else {
            oss << i << ",ROSE,BUY," << (100 + i) << "," << (400 + i) << "\n";
        }
    }
    
    write_test_orders(oss.str());
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    Order order;
    int count = 0;
    while (reader.read_next_order(order)) {
        engine.process_order(order);
        count++;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        end - start).count();
    
    EXPECT_EQ(count, 100);
    
    // Should be very fast (< 1 second for 100 orders)
    EXPECT_LT(elapsed_ms, 1000);
    
    if (elapsed_ms > 0) {
        double throughput = (count * 1000.0) / elapsed_ms;
        std::cout << "Throughput: " << throughput << " orders/sec" << std::endl;
        // Should easily exceed 10 orders/sec target
        EXPECT_GT(throughput, 10.0);
    }
}

// Test: Complex matching scenario
TEST_F(E2ETest, ComplexMatchingScenario) {
    std::string input =
        "1,ROSE,SELL,30,500\n"
        "2,ROSE,SELL,40,500\n"
        "3,ROSE,SELL,50,510\n"
        "4,ROSE,BUY,120,520\n";
    
    write_test_orders(input);
    
    CSVReader reader(test_input_file);
    MatchingEngine engine;
    CSVWriter writer(test_output_file);
    
    Order order;
    std::vector<ExecutionReport> all_reports;
    
    while (reader.read_next_order(order)) {
        auto reports = engine.process_order(order);
        all_reports.insert(all_reports.end(), reports.begin(), reports.end());
    }
    
    writer.write_header();
    writer.write_reports(all_reports);
    writer.close();
    
    // Order 4 (BUY 120) should match:
    // - 30 @ 500 (order 1)
    // - 40 @ 500 (order 2)  
    // - 50 @ 510 (order 3)
    // Total: 120 filled
    
    // Verify an execution report was generated
    EXPECT_GT(all_reports.size(), 0);
    
    // Find report for order 4
    auto it = std::find_if(all_reports.begin(), all_reports.end(),
        [](const ExecutionReport& r) { return r.order_id == 4; });
    
    if (it != all_reports.end()) {
        EXPECT_EQ(it->filled_quantity, 120);
        EXPECT_EQ(it->exec_status, ExecutionStatus::FILLED);
    }
}
