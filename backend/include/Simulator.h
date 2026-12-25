#pragma once
#include "AVLTree.h"
#include "CacheManager.h"
#include "Metrics.h"
#include "TraceGenerator.h"
#include <cstdint>
#include <string>
#include <vector>

struct SimulationConfig {
    std::size_t l1_capacity = 64;
    std::size_t l2_capacity = 256;
    ReplacementPolicy l1_policy = ReplacementPolicy::LRU;
    ReplacementPolicy l2_policy = ReplacementPolicy::LRU;
    CacheMode mode = CacheMode::Inclusive;
    std::uint64_t l1_cost = 1;
    std::uint64_t l2_cost = 10;
    std::uint64_t memory_cost = 100;
    std::uint64_t write_cost = 100;
};

struct StepResult {
    TraceRequest request;
    std::string status;
    std::string level;
    std::vector<CacheEntry> l1_snapshot;
    std::vector<CacheEntry> l2_snapshot;
    std::vector<int> evicted_ids;
};

class Simulator {
public:
    void configure(const SimulationConfig& config);
    void load_trace(const std::vector<TraceRequest>& trace);
    bool start();
    bool step();
    void pause();
    void resume();
    void reset();
    bool running() const;
    bool paused() const;
    bool complete() const;
    std::size_t position() const;
    const Metrics& metrics() const;
    const SimulationConfig& config() const;
    const StepResult& last_result() const;
    std::vector<CacheEntry> l1_snapshot() const;
    std::vector<CacheEntry> l2_snapshot() const;
    bool invalidate(int block_id);

private:
    void fetch_to_l1(const CacheEntry& entry, std::uint64_t timestamp,
                     std::vector<int>& evicted);
    void invalidate_inclusive_l2_victim(int block_id);

    SimulationConfig config_;
    std::unique_ptr<CacheManager> cache_;
    std::vector<TraceRequest> trace_;
    Metrics metrics_;
    StepResult last_result_;
    AVLTree ordered_metadata_;
    std::size_t position_ = 0;
    bool running_ = false;
    bool paused_ = false;
};
