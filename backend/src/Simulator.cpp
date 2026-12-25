#include "Simulator.h"
#include <stdexcept>

void Simulator::configure(const SimulationConfig& config) {
    if (config.l1_capacity < 1 || config.l1_capacity > 100000 ||
        config.l2_capacity < 1 || config.l2_capacity > 100000) {
        throw std::invalid_argument("cache capacities must be from 1 to 100000");
    }
    if (config.mode == CacheMode::Inclusive &&
        config.l2_capacity < config.l1_capacity) {
        throw std::invalid_argument("inclusive L2 capacity must be at least L1 capacity");
    }
    config_ = config;
    cache_ = std::make_unique<CacheManager>(
        config.l1_capacity, config.l2_capacity,
        config.l1_policy, config.l2_policy, config.mode);
    reset();
}

void Simulator::load_trace(const std::vector<TraceRequest>& trace) {
    if (trace.size() > 1000000) {
        throw std::invalid_argument("trace exceeds 1,000,000 requests");
    }
    trace_ = trace;
    reset();
}

bool Simulator::start() {
    if (!cache_) throw std::logic_error("simulation is not configured");
    running_ = true;
    paused_ = false;
    return running_;
}

void Simulator::pause() { paused_ = true; }
void Simulator::resume() { paused_ = false; }

void Simulator::reset() {
    if (cache_) cache_->clear();
    metrics_ = {};
    position_ = 0;
    running_ = false;
    paused_ = false;
    ordered_metadata_.clear();
    last_result_ = {};
}

bool Simulator::running() const { return running_; }
bool Simulator::paused() const { return paused_; }
bool Simulator::complete() const { return position_ >= trace_.size(); }
std::size_t Simulator::position() const { return position_; }
const Metrics& Simulator::metrics() const { return metrics_; }
const SimulationConfig& Simulator::config() const { return config_; }
const StepResult& Simulator::last_result() const { return last_result_; }
std::vector<CacheEntry> Simulator::l1_snapshot() const {
    return cache_ ? cache_->l1().snapshot() : std::vector<CacheEntry>{};
}
std::vector<CacheEntry> Simulator::l2_snapshot() const {
    return cache_ ? cache_->l2().snapshot() : std::vector<CacheEntry>{};
}

void Simulator::invalidate_inclusive_l2_victim(int block_id) {
    if (cache_->mode() == CacheMode::Inclusive) cache_->l1().erase(block_id);
}

void Simulator::fetch_to_l1(const CacheEntry& entry, std::uint64_t timestamp,
                            std::vector<int>& evicted) {
    CacheEntry copy = entry;
    copy.last_used = timestamp;
    auto victim = cache_->l1().insert(copy, timestamp);
    if (victim) {
        evicted.push_back(victim->block_id);
        metrics_.l1_evictions++;
        if (cache_->mode() == CacheMode::Exclusive) {
            CacheEntry moved = *victim;
            auto l2_victim = cache_->l2().insert(moved, timestamp);
            if (l2_victim) {
                metrics_.l2_evictions++;
            }
        }
    }
}

bool Simulator::invalidate(int block_id) {
    bool removed = false;
    removed = cache_->l1().erase(block_id) || removed;
    if (cache_->l2().erase(block_id)) removed = true;
    if (removed) metrics_.invalidations++;
    return removed;
}

bool Simulator::step() {
    if (!cache_) throw std::logic_error("simulation is not configured");
    if (!running_ || paused_ || position_ >= trace_.size()) return false;
    TraceRequest request = trace_[position_++];
    StepResult result;
    result.request = request;
    result.evicted_ids.clear();
    metrics_.total_requests++;
    if (request.operation == 'W' || request.operation == 'U')
        metrics_.write_operations++;
    else metrics_.read_operations++;

    CacheEntry entry;
    entry.block_id = request.block_id;
    entry.priority = request.priority;
    entry.dirty = request.operation == 'W' || request.operation == 'U';
    bool l1_hit = cache_->l1().get(request.block_id, request.timestamp, entry);
    if (l1_hit) {
        metrics_.l1.hits++;
        metrics_.simulated_cost += config_.l1_cost;
        result.status = "hit";
        result.level = "L1";
        if (cache_->mode() == CacheMode::Inclusive &&
            cache_->l2().contains(request.block_id)) {
            cache_->l2().get(request.block_id, request.timestamp, entry);
        }
    } else {
        metrics_.l1.misses++;
        bool l2_hit = cache_->l2().get(request.block_id, request.timestamp, entry);
        if (l2_hit) {
            metrics_.l2.hits++;
            metrics_.simulated_cost += config_.l2_cost;
            if (cache_->mode() == CacheMode::Exclusive) {
                cache_->l2().erase(request.block_id);
            }
            std::vector<int> evicted;
            fetch_to_l1(entry, request.timestamp, evicted);
            result.evicted_ids = evicted;
            metrics_.promotions++;
            result.status = "hit";
            result.level = "L2";
        } else {
            metrics_.l2.misses++;
            metrics_.main_memory_accesses++;
            metrics_.simulated_cost += config_.memory_cost;
            CacheEntry fresh{request.block_id, request.priority, 1,
                             request.timestamp, 0,
                             request.operation == 'W' || request.operation == 'U'};
            if (cache_->mode() == CacheMode::Inclusive) {
                auto l2_victim = cache_->l2().insert(fresh, request.timestamp);
                if (l2_victim) {
                    metrics_.l2_evictions++;
                    invalidate_inclusive_l2_victim(l2_victim->block_id);
                    result.evicted_ids.push_back(l2_victim->block_id);
                }
            }
            std::vector<int> evicted;
            fetch_to_l1(fresh, request.timestamp, evicted);
            result.evicted_ids.insert(result.evicted_ids.end(),
                                      evicted.begin(), evicted.end());
            result.status = "miss";
            result.level = "Main Memory";
        }
    }
    if (request.operation == 'W' || request.operation == 'U')
        metrics_.simulated_cost += config_.write_cost;
    ordered_metadata_.insert(request.block_id);
    result.l1_snapshot = cache_->l1().snapshot();
    result.l2_snapshot = cache_->l2().snapshot();
    last_result_ = result;
    if (complete()) running_ = false;
    return true;
}
