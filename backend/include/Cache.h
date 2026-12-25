#pragma once

#include "CacheEntry.h"
#include <optional>
#include <string>
#include <vector>

enum class ReplacementPolicy { LRU, LFU, Priority };

std::string policy_name(ReplacementPolicy policy);
ReplacementPolicy policy_from_string(const std::string& value);

class Cache {
public:
    virtual ~Cache() = default;
    virtual bool contains(int block_id) const = 0;
    virtual bool get(int block_id, std::uint64_t timestamp, CacheEntry& entry) = 0;
    virtual std::optional<CacheEntry> insert(const CacheEntry& entry,
                                             std::uint64_t timestamp) = 0;
    virtual bool erase(int block_id) = 0;
    virtual std::optional<CacheEntry> erase_front() = 0;
    virtual std::size_t size() const = 0;
    virtual std::size_t capacity() const = 0;
    virtual std::uint64_t evictions() const = 0;
    virtual std::vector<CacheEntry> snapshot() const = 0;
};
