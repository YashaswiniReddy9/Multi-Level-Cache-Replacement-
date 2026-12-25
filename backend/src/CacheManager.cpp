#include "CacheManager.h"

CacheManager::CacheManager(std::size_t l1_capacity, std::size_t l2_capacity,
                           ReplacementPolicy l1_policy,
                           ReplacementPolicy l2_policy, CacheMode mode)
    : l1_(make_cache(l1_capacity, l1_policy)),
      l2_(make_cache(l2_capacity, l2_policy)),
      mode_(mode) {}

std::unique_ptr<Cache> CacheManager::make_cache(std::size_t capacity,
                                                 ReplacementPolicy policy) {
    if (policy == ReplacementPolicy::LFU) return std::make_unique<LFUCache>(capacity);
    if (policy == ReplacementPolicy::Priority) {
        return std::make_unique<PriorityCache>(capacity);
    }
    return std::make_unique<LRUCache>(capacity);
}

Cache& CacheManager::l1() { return *l1_; }
Cache& CacheManager::l2() { return *l2_; }
const Cache& CacheManager::l1() const { return *l1_; }
const Cache& CacheManager::l2() const { return *l2_; }
CacheMode CacheManager::mode() const { return mode_; }

void CacheManager::clear() {
    // Erase by snapshot so clearing also works for policy-specific implementations.
    for (const CacheEntry& entry : l1().snapshot()) l1().erase(entry.block_id);
    for (const CacheEntry& entry : l2().snapshot()) l2().erase(entry.block_id);
}
