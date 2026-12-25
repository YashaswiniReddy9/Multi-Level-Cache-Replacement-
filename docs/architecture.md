# Architecture

The browser sends JSON REST requests to the C++ HTTP server. The server owns
one `Simulator`, which owns a `CacheManager`, two policy-specific caches,
performance metrics, and an AVL-ordered metadata index.

```text
Browser -> REST API -> Simulator -> CacheManager -> L1 and L2 Cache
                                  -> AVL metadata
                                  -> Metrics
                                  -> Trace generator
```

`CacheManager` selects LRU, LFU, or priority cache implementations for L1 and
L2 independently. `Simulator::step()` performs exactly one request and returns
the result, cache snapshots, and eviction IDs for frontend visualization.
