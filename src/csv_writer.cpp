#include "csv_writer.h"
#include <iostream>

CSVWriter::CSVWriter(const std::string& filepath)
    : filename(filepath), report_count(0) {
    file.open(filepath);
    if (!file.is_open()) {
        std::cerr << "ERROR: Could not open output CSV file: " << filepath << std::endl;
    }
}

CSVWriter::~CSVWriter() {
    close();
}

bool CSVWriter::is_open() const {
    return file.is_open() && file.good();
}

void CSVWriter::close() {
    if (file.is_open()) {
        file.flush();
        file.close();
    }
}

std::string CSVWriter::status_to_string(ExecutionStatus status) const {
    switch (status) {
        case ExecutionStatus::FILLED:
            return "FILLED";
        case ExecutionStatus::PARTIALLY_FILLED:
            return "PARTIALLY_FILLED";
        case ExecutionStatus::REJECTED:
            return "REJECTED";
        default:
            return "UNKNOWN";
    }
}

std::string CSVWriter::side_to_string(OrderSide side) const {
    return (side == OrderSide::BUY) ? "BUY" : "SELL";
}

void CSVWriter::write_header() {
    if (is_open()) {
        file << "Order_ID,Instrument,Side,Exec Status,Quantity,Price" << std::endl;
    }
}

void CSVWriter::write_report(const ExecutionReport& report) {
    if (!is_open()) {
        return;
    }
    
    file << report.order_id << ","
         << report.instrument << ","
         << side_to_string(report.side) << ","
         << status_to_string(report.exec_status) << ","
         << report.filled_quantity << ","
         << report.filled_price << std::endl;
    
    report_count++;
}

void CSVWriter::write_reports(const std::vector<ExecutionReport>& reports) {
    for (const auto& report : reports) {
        write_report(report);
    }
}
