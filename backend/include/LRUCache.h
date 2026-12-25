#pragma once

#include "Cache.h"
#include <list>
#include <unordered_map>

class LRUCache : public Cache {
public:
    explicit LRUCache(std::size_t capacity);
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
    std::size_t capacity_;
    std::uint64_t evictions_ = 0;
    std::list<CacheEntry> recency_;
    std::unordered_map<int, std::list<CacheEntry>::iterator> entries_;
};
