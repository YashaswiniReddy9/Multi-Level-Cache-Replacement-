#pragma once
#include "Cache.h"
#include <queue>
#include <unordered_map>

class LFUCache : public Cache {
public:
    explicit LFUCache(std::size_t capacity);
    bool contains(int block_id) const override;
    bool get(int block_id, std::uint64_t timestamp, CacheEntry& entry) override;
    std::optional<CacheEntry> insert(const CacheEntry& entry,
                                     std::uint64_t timestamp) override;
    bool erase(int block_id) override;
    std::optional<CacheEntry> erase_front() override;
    std::size_t size() const override;
    std::size_t capacity() const override;
    std::uint64_t evictions() const override;
    std::vector<CacheEntry> snapshot() const override;

private:
    struct Candidate {
        int block_id = 0;
        std::uint64_t frequency = 0;
        std::uint64_t last_used = 0;
        std::uint64_t version = 0;
    };
    struct Compare {
        bool operator()(const Candidate& a, const Candidate& b) const;
    };
    std::unordered_map<int, CacheEntry> entries_;
    std::priority_queue<Candidate, std::vector<Candidate>, Compare> heap_;
    std::size_t capacity_;
    std::uint64_t evictions_ = 0;
    void push_candidate(const CacheEntry& entry);
    void rebuild_heap();
};
