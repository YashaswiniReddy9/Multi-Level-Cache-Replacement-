#include "PriorityCache.h"
#include <cassert>
#include <iostream>

int main() {
    PriorityCache cache(2);
    cache.insert({1,1,1,1,0,false}, 1);
    cache.insert({2,10,1,2,0,false}, 2);
    cache.insert({3,5,1,3,0,false}, 3);
    assert(!cache.contains(1));
    assert(cache.contains(2) && cache.contains(3));
    CacheEntry entry;
    assert(cache.get(3, 4, entry));
    assert(cache.evictions() == 1);
    std::cout << "test_priority passed\n";
}
