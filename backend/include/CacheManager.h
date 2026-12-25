#pragma once
#include "Cache.h"
#include "LRUCache.h"
#include "LFUCache.h"
#include "PriorityCache.h"
#include <memory>

enum class CacheMode { Inclusive, Exclusive };

class CacheManager {
public:
    CacheManager(std::size_t l1_capacity, std::size_t l2_capacity,
                 ReplacementPolicy l1_policy, ReplacementPolicy l2_policy,
                 CacheMode mode);
    Cache& l1();
    Cache& l2();
    const Cache& l1() const;
    const Cache& l2() const;
    CacheMode mode() const;
    void clear();

private:
    std::unique_ptr<Cache> make_cache(std::size_t capacity,
                                      ReplacementPolicy policy);
    std::unique_ptr<Cache> l1_;
    std::unique_ptr<Cache> l2_;
    CacheMode mode_;
};
