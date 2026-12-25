#include "Cache.h"
#include <algorithm>

std::string policy_name(ReplacementPolicy policy) {
    switch (policy) {
    case ReplacementPolicy::LRU: return "LRU";
    case ReplacementPolicy::LFU: return "LFU";
    case ReplacementPolicy::Priority: return "Priority";
    }
    return "LRU";
}

ReplacementPolicy policy_from_string(const std::string& value) {
    std::string normalized = value;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (normalized == "lfu") return ReplacementPolicy::LFU;
    if (normalized == "priority" || normalized == "priority-aware") {
        return ReplacementPolicy::Priority;
    }
    return ReplacementPolicy::LRU;
}
