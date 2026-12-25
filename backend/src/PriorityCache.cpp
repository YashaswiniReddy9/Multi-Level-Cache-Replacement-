#include "PriorityCache.h"

PriorityCache::PriorityCache(std::size_t capacity) : capacity_(capacity) {}

bool PriorityCache::Compare::operator()(const Candidate& a,
                                        const Candidate& b) const {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.last_used != b.last_used) return a.last_used > b.last_used;
    return a.block_id > b.block_id;
}

void PriorityCache::push_candidate(const CacheEntry& entry) {
    heap_.push({entry.block_id, entry.priority, entry.last_used, entry.version});
}

bool PriorityCache::contains(int block_id) const {
    return entries_.find(block_id) != entries_.end();
}

bool PriorityCache::get(int block_id, std::uint64_t timestamp, CacheEntry& entry) {
    auto found = entries_.find(block_id);
    if (found == entries_.end()) return false;
    found->second.priority = entry.priority;
    found->second.dirty = found->second.dirty || entry.dirty;
    found->second.frequency++;
    found->second.last_used = timestamp;
    found->second.version++;
    entry = found->second;
    push_candidate(entry);
    return true;
}

std::optional<CacheEntry> PriorityCache::insert(const CacheEntry& entry,
                                                std::uint64_t timestamp) {
    if (contains(entry.block_id)) {
        CacheEntry copy = entry;
        copy.last_used = timestamp;
        copy.version++;
        entries_[entry.block_id] = copy;
        push_candidate(copy);
        return std::nullopt;
    }
    std::optional<CacheEntry> victim;
    if (entries_.size() >= capacity_) victim = erase_front();
    CacheEntry copy = entry;
    copy.last_used = timestamp;
    copy.version++;
    entries_[entry.block_id] = copy;
    push_candidate(copy);
    return victim;
}

bool PriorityCache::erase(int block_id) {
    return entries_.erase(block_id) != 0;
}

std::optional<CacheEntry> PriorityCache::erase_front() {
    while (!heap_.empty()) {
        Candidate candidate = heap_.top();
        heap_.pop();
        auto found = entries_.find(candidate.block_id);
        if (found == entries_.end()) continue;
        if (found->second.priority != candidate.priority ||
            found->second.last_used != candidate.last_used ||
            found->second.version != candidate.version) continue;
        CacheEntry victim = found->second;
        entries_.erase(found);
        evictions_++;
        return victim;
    }
    return std::nullopt;
}

std::size_t PriorityCache::size() const { return entries_.size(); }
std::size_t PriorityCache::capacity() const { return capacity_; }
std::uint64_t PriorityCache::evictions() const { return evictions_; }

std::vector<CacheEntry> PriorityCache::snapshot() const {
    std::vector<CacheEntry> result;
    for (const auto& pair : entries_) result.push_back(pair.second);
    return result;
}
