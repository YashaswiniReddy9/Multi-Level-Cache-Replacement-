# Time and Space Complexity

| Operation | Complexity |
|---|---|
| LRU lookup | Expected O(1) |
| LRU recency update | O(1) |
| LRU eviction | O(1) |
| LFU lookup | Expected O(1) |
| LFU candidate insertion/eviction | O(log C) |
| Priority lookup | Expected O(1) |
| Priority candidate insertion/eviction | O(log C) |
| AVL insert/delete/search | O(log n) |
| AVL inorder traversal | O(n) |
| Single simulation step | O(1) LRU; O(log C) LFU/Priority |

Each cache level stores O(C) entries. Heap stale entries are bounded between
rebuilds and rebuilds at over 4C. A complete run of R requests uses O(R) for
LRU and O(R log C) for heap policies, with O(C) cache storage per level.
