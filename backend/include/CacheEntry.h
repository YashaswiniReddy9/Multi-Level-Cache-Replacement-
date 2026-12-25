#pragma once

#include <cstdint>
#include <string>

struct CacheEntry {
    int block_id = 0;
    int priority = 0;
    std::uint64_t frequency = 1;
    std::uint64_t last_used = 0;
    std::uint64_t version = 0;
    bool dirty = false;
};
