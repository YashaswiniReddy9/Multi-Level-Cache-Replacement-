#include "LRUCache.h"
#include <cassert>
#include <iostream>

int main() {
    LRUCache cache(2);
    cache.insert({1,1,1,1,0,false}, 1);
    cache.insert({2,1,1,2,0,false}, 2);
    CacheEntry entry;
    assert(cache.get(1, 3, entry));
    cache.insert({3,1,1,3,0,false}, 3);
    assert(!cache.contains(2));
    assert(cache.contains(1) && cache.contains(3));
    assert(cache.evictions() == 1);
    std::cout << "test_lru passed\n";
}
