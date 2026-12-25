#include "TraceGenerator.h"
#include <algorithm>
#include <cctype>
#include <random>
#include <sstream>
#include <stdexcept>

TraceKind TraceGenerator::kind_from_string(const std::string& value) {
    std::string s = value;
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (s == "scan") return TraceKind::Scan;
    if (s == "cyclic") return TraceKind::Cyclic;
    if (s == "random") return TraceKind::Random;
    return TraceKind::Locality;
}

std::vector<TraceRequest> TraceGenerator::generate(
    TraceKind kind, std::size_t count, int address_range, double write_ratio,
    int priority_max, std::uint32_t seed) {
    if (count > 1000000) throw std::invalid_argument("request count exceeds 1,000,000");
    if (address_range <= 0) throw std::invalid_argument("address range must be positive");
    if (write_ratio < 0.0 || write_ratio > 1.0) {
        throw std::invalid_argument("write ratio must be between 0 and 1");
    }
    std::mt19937 random(seed);
    std::uniform_int_distribution<int> address(0, address_range - 1);
    std::uniform_int_distribution<int> priority(0, std::max(0, priority_max));
    std::uniform_real_distribution<double> choice(0.0, 1.0);
    std::size_t hot_size = std::max<std::size_t>(1, std::size_t(address_range / 8));
    std::vector<TraceRequest> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        int block = 0;
        if (kind == TraceKind::Locality) {
            block = choice(random) < 0.8
                ? static_cast<int>(random() % hot_size)
                : address(random);
        } else if (kind == TraceKind::Scan) {
            block = static_cast<int>(i % address_range);
        } else if (kind == TraceKind::Cyclic) {
            block = static_cast<int>((i * 37) % std::max(1, address_range));
        } else {
            block = address(random);
        }
        char operation = choice(random) < write_ratio ? 'W' : 'R';
        result.push_back({block, operation, priority(random), i + 1});
    }
    return result;
}

std::vector<TraceRequest> TraceGenerator::import_csv(const std::string& csv) {
    std::istringstream input(csv);
    std::string line;
    std::vector<TraceRequest> result;
    std::size_t line_number = 0;
    while (std::getline(input, line)) {
        line_number++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::istringstream row(line);
        std::string operation_text, block_text, priority_text, timestamp_text;
        if (!std::getline(row, operation_text, ',')) {
            throw std::invalid_argument("missing operation on line " +
                                        std::to_string(line_number));
        }
        operation_text.erase(0, operation_text.find_first_not_of(" \t"));
        operation_text.erase(operation_text.find_last_not_of(" \t") + 1);
        block_text.clear();
        std::string operation_lower = operation_text;
        std::transform(operation_lower.begin(), operation_lower.end(),
                       operation_lower.begin(),
                       [](unsigned char c) {
                           return static_cast<char>(std::tolower(c));
                       });
        if (operation_lower == "operation") continue;
        if (!std::getline(row, block_text, ',')) {
            throw std::invalid_argument("missing block_id on line " +
                                        std::to_string(line_number));
        }
        std::getline(row, priority_text, ',');
        std::getline(row, timestamp_text, ',');
        std::transform(operation_text.begin(), operation_text.end(),
                       operation_text.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (operation_text != "R" && operation_text != "W" &&
            operation_text != "U" && operation_text != "READ" &&
            operation_text != "WRITE" && operation_text != "UPDATE") {
            throw std::invalid_argument("invalid operation on line " +
                                        std::to_string(line_number));
        }
        char operation = (operation_text == "W" || operation_text == "WRITE")
            ? 'W' : (operation_text == "U" || operation_text == "UPDATE")
            ? 'U' : 'R';
        int block = 0;
        try {
            block = std::stoi(block_text);
        } catch (...) {
            throw std::invalid_argument("invalid block_id on line " +
                                        std::to_string(line_number));
        }
        int priority = 0;
        if (!priority_text.empty()) {
            try { priority = std::stoi(priority_text); }
            catch (...) { throw std::invalid_argument("invalid priority on line " +
                                                      std::to_string(line_number)); }
        }
        std::uint64_t timestamp = result.size() + 1;
        if (!timestamp_text.empty()) {
            try { timestamp = std::stoull(timestamp_text); }
            catch (...) { throw std::invalid_argument("invalid timestamp on line " +
                                                      std::to_string(line_number)); }
        }
        if (result.size() >= 1000000) {
            throw std::invalid_argument("trace exceeds 1,000,000 requests");
        }
        result.push_back({block, operation, priority, timestamp});
    }
    return result;
}

std::string TraceGenerator::export_csv(const std::vector<TraceRequest>& requests) {
    std::ostringstream output;
    output << "operation,block_id,priority,timestamp\n";
    for (const TraceRequest& request : requests) {
        output << request.operation << ',' << request.block_id << ','
               << request.priority << ',' << request.timestamp << '\n';
    }
    return output.str();
}
