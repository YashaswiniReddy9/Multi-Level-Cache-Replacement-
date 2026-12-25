#pragma once
#include <cstdint>

struct LevelMetrics {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
};

struct Metrics {
    std::uint64_t total_requests = 0;
    std::uint64_t read_operations = 0;
    std::uint64_t write_operations = 0;
    LevelMetrics l1;
    LevelMetrics l2;
    std::uint64_t main_memory_accesses = 0;
    std::uint64_t l1_evictions = 0;
    std::uint64_t l2_evictions = 0;
    std::uint64_t invalidations = 0;
    std::uint64_t simulated_cost = 0;
    std::uint64_t promotions = 0;
};
