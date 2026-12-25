#pragma once
#include "CacheEntry.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class TraceKind { Locality, Scan, Cyclic, Random };

struct TraceRequest {
    int block_id = 0;
    char operation = 'R';
    int priority = 0;
    std::uint64_t timestamp = 0;
};

class TraceGenerator {
public:
    static TraceKind kind_from_string(const std::string& value);
    static std::vector<TraceRequest> generate(TraceKind kind, std::size_t count,
                                              int address_range, double write_ratio,
                                              int priority_max, std::uint32_t seed);
    static std::vector<TraceRequest> import_csv(const std::string& csv);
    static std::string export_csv(const std::vector<TraceRequest>& requests);
};
