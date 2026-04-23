#ifndef CSV_WRITER_H
#define CSV_WRITER_H

#include "execution_report.h"
#include <string>
#include <fstream>
#include <vector>

// Writes execution reports to CSV file
// Output format: Order_ID,Instrument,Side,Exec Status,Quantity,Price
class CSVWriter {
private:
    std::ofstream file;
    std::string filename;
    int report_count;
    
    // Convert ExecutionStatus to string
    std::string status_to_string(ExecutionStatus status) const;
    
    // Convert OrderSide to string
    std::string side_to_string(OrderSide side) const;

public:
    CSVWriter(const std::string& filepath);
    ~CSVWriter();
    
    // Write header row to file
    void write_header();
    
    // Write a single execution report
    void write_report(const ExecutionReport& report);
    
    // Write multiple reports
    void write_reports(const std::vector<ExecutionReport>& reports);
    
    // Check if writer is ready
    bool is_open() const;
    
    // Get total reports written
    int get_report_count() const { return report_count; }
    
    // Close file
    void close();
};

#endif // CSV_WRITER_H
