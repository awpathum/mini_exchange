#include "csv_reader.h"
#include <sstream>
#include <iostream>
#include <algorithm>

CSVReader::CSVReader(const std::string& filepath)
    : filename(filepath), line_number(0), error_count(0) {
    file.open(filepath);
    if (!file.is_open()) {
        std::cerr << "ERROR: Could not open CSV file: " << filepath << std::endl;
    }
}

CSVReader::~CSVReader() {
    close();
}

bool CSVReader::is_open() const {
    return file.is_open() && file.good();
}

void CSVReader::close() {
    if (file.is_open()) {
        file.close();
    }
}

// Helper to trim whitespace from string
static std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

Order* CSVReader::parse_line(const std::string& line) {
    // Skip empty lines and comments
    std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
        return nullptr;
    }
    
    // Split by comma
    std::stringstream ss(trimmed);
    std::vector<std::string> fields;
    std::string field;
    
    while (std::getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }
    
    // Expected: Ord_ID, Instrument, Side, Quantity, Price
    if (fields.size() != 5) {
        std::cerr << "WARNING: Line " << line_number 
                  << " has " << fields.size() << " fields, expected 5. Skipping." << std::endl;
        error_count++;
        return nullptr;
    }
    
    try {
        uint64_t order_id = std::stoull(fields[0]);
        std::string instrument = fields[1];
        std::string side_str = fields[2];
        uint32_t quantity = std::stoul(fields[3]);
        uint32_t price = std::stoul(fields[4]);
        
        // Validate instrument not empty
        if (instrument.empty()) {
            throw std::invalid_argument("Instrument cannot be empty");
        }
        
        // Validate quantity > 0
        if (quantity == 0) {
            throw std::invalid_argument("Quantity must be > 0");
        }
        
        // Validate price > 0
        if (price == 0) {
            throw std::invalid_argument("Price must be > 0");
        }
        
        // Parse side
        OrderSide side;
        if (side_str == "BUY") {
            side = OrderSide::BUY;
        } else if (side_str == "SELL") {
            side = OrderSide::SELL;
        } else {
            throw std::invalid_argument("Side must be BUY or SELL");
        }
        
        return new Order(order_id, instrument, side, quantity, price);
        
    } catch (const std::exception& e) {
        std::cerr << "WARNING: Line " << line_number << " parse error: " 
                  << e.what() << ". Skipping." << std::endl;
        error_count++;
        return nullptr;
    }
}

bool CSVReader::read_next_order(Order& order) {
    if (!is_open()) {
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        line_number++;
        
        Order* parsed = parse_line(line);
        if (parsed != nullptr) {
            order = *parsed;
            delete parsed;
            return true;
        }
    }
    
    return false;  // EOF reached
}
