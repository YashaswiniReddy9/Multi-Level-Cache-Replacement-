#include "LRUCache.h"

LRUCache::LRUCache(std::size_t capacity) : capacity_(capacity) {}

bool LRUCache::contains(int block_id) const {
    return entries_.find(block_id) != entries_.end();
}

bool LRUCache::get(int block_id, std::uint64_t timestamp, CacheEntry& entry) {
    auto found = entries_.find(block_id);
    if (found == entries_.end()) return false;
    CacheEntry value = *found->second;
    value.priority = entry.priority;
    value.dirty = found->second->dirty || entry.dirty;
    recency_.erase(found->second);
    value.frequency++;
    value.last_used = timestamp;
    value.version++;
    recency_.push_front(value);
    entries_[block_id] = recency_.begin();
    entry = value;
    return true;
}

std::optional<CacheEntry> LRUCache::insert(const CacheEntry& entry,
                                           std::uint64_t timestamp) {
    if (contains(entry.block_id)) {
        erase(entry.block_id);
        CacheEntry copy = entry;
        copy.last_used = timestamp;
        recency_.push_front(copy);
        entries_[entry.block_id] = recency_.begin();
        return std::nullopt;
    }
    std::optional<CacheEntry> victim;
    if (recency_.size() >= capacity_) victim = erase_front();
    CacheEntry copy = entry;
    copy.last_used = timestamp;
    recency_.push_front(copy);
    entries_[entry.block_id] = recency_.begin();
    return victim;
}

bool LRUCache::erase(int block_id) {
    auto found = entries_.find(block_id);
    if (found == entries_.end()) return false;
    recency_.erase(found->second);
    entries_.erase(found);
    return true;
}

std::optional<CacheEntry> LRUCache::erase_front() {
    if (recency_.empty()) return std::nullopt;
    CacheEntry victim = recency_.back();
    entries_.erase(victim.block_id);
    recency_.pop_back();
    evictions_++;
    return victim;
}

std::size_t LRUCache::size() const { return recency_.size(); }
std::size_t LRUCache::capacity() const { return capacity_; }
std::uint64_t LRUCache::evictions() const { return evictions_; }

std::vector<CacheEntry> LRUCache::snapshot() const {
    std::vector<CacheEntry> result;
    result.reserve(recency_.size());
    for (const CacheEntry& entry : recency_) result.push_back(entry);
    return result;
}
