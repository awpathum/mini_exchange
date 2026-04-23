#include "csv_reader.h"
#include "csv_writer.h"
#include "matching_engine.h"
#include <iostream>
#include <chrono>

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " <input_csv> <output_csv>" << std::endl;
    std::cout << "  input_csv:  Path to input market orders CSV" << std::endl;
    std::cout << "  output_csv: Path to output execution reports CSV" << std::endl;
    std::cout << std::endl;
    std::cout << "Input CSV format: Ord_ID,Instrument,Side,Quantity,Price" << std::endl;
    std::cout << "  Example: 1,UDS/LKR,BUY,100,500" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        print_usage(argv[0]);
        return 1;
    }
    
    std::string input_file = argv[1];
    std::string output_file = argv[2];
    
    std::cout << "=== Flower Exchange Order Matching Engine ===" << std::endl;
    std::cout << "Input:  " << input_file << std::endl;
    std::cout << "Output: " << output_file << std::endl;
    std::cout << std::endl;
    
    // Create reader and writer
    CSVReader reader(input_file);
    if (!reader.is_open()) {
        std::cerr << "FATAL: Cannot open input file" << std::endl;
        return 1;
    }
    
    CSVWriter writer(output_file);
    if (!writer.is_open()) {
        std::cerr << "FATAL: Cannot open output file" << std::endl;
        return 1;
    }
    
    // Write output header
    writer.write_header();
    
    // Create matching engine (single-threaded)
    MatchingEngine engine;
    
    // Read orders and process them
    auto start_time = std::chrono::high_resolution_clock::now();
    int orders_processed = 0;
    Order order;
    
    std::cout << "Processing orders..." << std::endl;
    
    while (reader.read_next_order(order)) {
        // Process the order through the matching engine
        auto reports = engine.process_order(order);
        
        // Write execution reports to output
        writer.write_reports(reports);
        
        orders_processed++;
    }
    
    std::cout << "Read " << orders_processed << " orders from input file" << std::endl;
    if (reader.get_error_count() > 0) {
        std::cout << "Skipped " << reader.get_error_count() << " invalid lines" << std::endl;
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        end_time - start_time).count();
    
    // Close output file
    writer.close();
    reader.close();
    
    // Print statistics
    std::cout << std::endl;
    std::cout << "=== Statistics ===" << std::endl;
    std::cout << "Orders processed:      " << orders_processed << std::endl;
    std::cout << "Execution reports:     " << writer.get_report_count() << std::endl;
    std::cout << "Elapsed time:          " << elapsed_ms << " ms" << std::endl;
    if (elapsed_ms > 0) {
        double throughput = (orders_processed * 1000.0) / elapsed_ms;
        std::cout << "Throughput:            " << throughput << " orders/sec" << std::endl;
    }
    
    std::cout << std::endl;
    std::cout << "Output written to: " << output_file << std::endl;
    
    return 0;
}
