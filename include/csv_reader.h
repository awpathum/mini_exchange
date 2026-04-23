#ifndef CSV_READER_H
#define CSV_READER_H

#include "order.h"
#include <string>
#include <vector>
#include <fstream>

// Reads market orders from CSV file
// Expected format: Ord_ID,Instrument,Side,Quantity,Price
class CSVReader {
private:
    std::ifstream file;
    std::string filename;
    int line_number;
    int error_count;
    
    // Parse a CSV line and return Order if valid
    // Returns nullptr if parsing fails
    Order* parse_line(const std::string& line);

public:
    CSVReader(const std::string& filepath);
    ~CSVReader();
    
    // Read next order from file
    // Returns true if order successfully read, false if EOF or error
    bool read_next_order(Order& order);
    
    // Check if reader is ready
    bool is_open() const;
    
    // Get total errors encountered
    int get_error_count() const { return error_count; }
    
    // Get current line number (for error reporting)
    int get_line_number() const { return line_number; }
    
    // Close file
    void close();
};

#endif // CSV_READER_H
