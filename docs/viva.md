# Viva Questions and Answers

1. **What is inclusive caching?**
   Every block in L1 also exists in L2. L2 eviction removes the corresponding
   L1 copy.

2. **What is exclusive caching?**
   A block exists in only one level. An L1 eviction moves it to L2, and an L2
   hit promotes it to L1.

3. **Why is unordered_map used?**
   It provides expected O(1) block lookup.

4. **Why is a manual/ordered recency structure used for LRU?**
   It makes hit and eviction updates O(1) and avoids scanning all entries.

5. **How does LFU choose a victim?**
   Lowest frequency first, oldest last-use timestamp second, and block ID for
   deterministic ties.

6. **How are stale LFU heap entries handled?**
   Every update creates a versioned candidate. Popped candidates are checked
   against the live entry; mismatches are ignored. The heap rebuilds above 4C.

7. **How does priority replacement work?**
   Lowest integer priority is evicted first; equal priorities use least-recent
   timestamp and block ID.

8. **How are frequencies kept during promotion?**
   The block metadata is copied from L2 to L1 during promotion. Its frequency
   and priority remain available to the destination policy.

9. **What does the AVL tree maintain?**
   Ordered block-ID metadata for demonstration of balanced search, insertion,
   deletion, search, and inorder traversal.

10. **What is the overall hit ratio?**
    `(L1 hits + L2 hits) / total requests`.

11. **How is write cost counted?**
    Each write adds the configured write cost once. The access cost itself is
    counted once from L1, L2, or main memory; no request is counted twice.
