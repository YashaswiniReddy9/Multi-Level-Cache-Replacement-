# Replacement and Cache Algorithms

## LRU

LRU uses an `unordered_map` from block ID to a doubly linked list iterator and
a manually accessed `std::list` for recency. Hits move entries to the front.
The back is the least recently used entry.

## LFU

LFU stores live entries in `unordered_map` and candidate entries in a min
`priority_queue`. The heap key is frequency, then last-used timestamp, then
block ID. Hits push a new candidate with a version number. Popped stale entries
are ignored. The heap rebuilds when its size exceeds four times live entries.

## Priority-aware

Priority-aware replacement evicts the smallest integer priority first. Equal
priorities use last-used timestamp and block ID for deterministic LRU-style
tie-breaking. Heap updates use the same lazy stale-entry mechanism.

## Dirty blocks

Writes set the entry dirty flag. Dirty state is preserved through promotions.
Write operations add the configured write cost and conceptually write through
to main memory. Eviction of a dirty block would normally require a writeback;
this simulator reports the write and write cost at the request point rather than
double-counting backing-store cost.
