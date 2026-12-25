#include "LFUCache.h"
#include <cassert>
#include <iostream>

int main() {
    LFUCache cache(2);
    cache.insert({1,1,1,1,0,false}, 1);
    cache.insert({2,1,1,2,0,false}, 2);
    CacheEntry entry;
    assert(cache.get(1, 3, entry));
    cache.insert({3,1,1,3,0,false}, 3);
    assert(!cache.contains(2));
    assert(cache.contains(1) && cache.contains(3));
    for (int i = 0; i < 100; ++i) {
        cache.get(i % 2 ? 1 : 3, 100 + i, entry);
    }
    assert(cache.size() == 2);
    std::cout << "test_lfu passed\n";
}
