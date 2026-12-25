#include "LFUCache.h"

LFUCache::LFUCache(std::size_t capacity) : capacity_(capacity) {}

bool LFUCache::contains(int block_id) const {
    return entries_.find(block_id) != entries_.end();
}

bool LFUCache::Compare::operator()(const Candidate& a, const Candidate& b) const {
    if (a.frequency != b.frequency) return a.frequency > b.frequency;
    if (a.last_used != b.last_used) return a.last_used > b.last_used;
    return a.block_id > b.block_id;
}

void LFUCache::push_candidate(const CacheEntry& entry) {
    heap_.push({entry.block_id, entry.frequency, entry.last_used, entry.version});
}

void LFUCache::rebuild_heap() {
    decltype(heap_) rebuilt;
    heap_.swap(rebuilt);
    for (const auto& pair : entries_) push_candidate(pair.second);
}

bool LFUCache::get(int block_id, std::uint64_t timestamp, CacheEntry& entry) {
    auto found = entries_.find(block_id);
    if (found == entries_.end()) return false;
    found->second.priority = entry.priority;
    found->second.dirty = found->second.dirty || entry.dirty;
    found->second.frequency++;
    found->second.last_used = timestamp;
    found->second.version++;
    entry = found->second;
    push_candidate(entry);
    if (heap_.size() > entries_.size() * 4) rebuild_heap();
    return true;
}

std::optional<CacheEntry> LFUCache::insert(const CacheEntry& entry,
                                           std::uint64_t timestamp) {
    if (contains(entry.block_id)) {
        CacheEntry copy = entry;
        copy.last_used = timestamp;
        copy.version++;
        entries_[entry.block_id] = copy;
        push_candidate(copy);
        if (heap_.size() > entries_.size() * 4) rebuild_heap();
        return std::nullopt;
    }
    std::optional<CacheEntry> victim;
    if (entries_.size() >= capacity_) {
        victim = erase_front();
    }
    CacheEntry copy = entry;
    copy.last_used = timestamp;
    copy.version++;
    entries_[entry.block_id] = copy;
    push_candidate(copy);
    if (heap_.size() > entries_.size() * 4) rebuild_heap();
    return victim;
}

bool LFUCache::erase(int block_id) {
    auto found = entries_.find(block_id);
    if (found == entries_.end()) return false;
    entries_.erase(found);
    if (heap_.size() > entries_.size() * 4) rebuild_heap();
    return true;
}

std::optional<CacheEntry> LFUCache::erase_front() {
    while (!heap_.empty()) {
        Candidate candidate = heap_.top();
        heap_.pop();
        auto found = entries_.find(candidate.block_id);
        if (found == entries_.end()) continue;
        if (found->second.frequency != candidate.frequency ||
            found->second.last_used != candidate.last_used ||
            found->second.version != candidate.version) continue;
        CacheEntry victim = found->second;
        entries_.erase(found);
        evictions_++;
        if (heap_.size() > entries_.size() * 4) rebuild_heap();
        return victim;
    }
    return std::nullopt;
}

std::size_t LFUCache::size() const { return entries_.size(); }
std::size_t LFUCache::capacity() const { return capacity_; }
std::uint64_t LFUCache::evictions() const { return evictions_; }

std::vector<CacheEntry> LFUCache::snapshot() const {
    std::vector<CacheEntry> result;
    result.reserve(entries_.size());
    for (const auto& pair : entries_) result.push_back(pair.second);
    return result;
}
