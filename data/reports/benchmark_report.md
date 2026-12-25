# Measured Benchmark Report

Requests per trace: 100000

Seed: 2026

L1 capacity: 64; L2 capacity: 256; L1 cost: 1; L2 cost: 10; main-memory cost: 100; write cost: 100.

| Trace | Mode | Policy | Hit ratio | Miss ratio | Evictions | Average cost | Time (ms) |
|---|---|---|---:|---:|---:|---:|---:|
| locality | inclusive | LRU | 32.8130% | 67.1870% | 158430 | 89.825 | 152.248 |
| locality | inclusive | LFU | 41.1760% | 58.8240% | 111857 | 82.130 | 154.878 |
| locality | inclusive | Priority | 10.0470% | 89.9530% | 109318 | 110.468 | 261.700 |
| locality | exclusive | LRU | 40.4110% | 59.5890% | 150768 | 82.987 | 150.693 |
| locality | exclusive | LFU | 51.3620% | 48.6380% | 138048 | 72.972 | 163.292 |
| locality | exclusive | Priority | 12.2570% | 87.7430% | 180273 | 108.447 | 242.651 |
| scan | inclusive | LRU | 0.0000% | 100.0000% | 199680 | 120.190 | 152.133 |
| scan | inclusive | LFU | 0.0000% | 100.0000% | 199680 | 120.190 | 159.866 |
| scan | inclusive | Priority | 0.0000% | 100.0000% | 109464 | 120.190 | 239.954 |
| scan | exclusive | LRU | 0.0000% | 100.0000% | 199616 | 120.190 | 153.513 |
| scan | exclusive | LFU | 0.0000% | 100.0000% | 199616 | 120.190 | 158.405 |
| scan | exclusive | Priority | 0.0000% | 100.0000% | 199616 | 120.190 | 241.847 |
| cyclic | inclusive | LRU | 0.0000% | 100.0000% | 199680 | 120.190 | 152.246 |
| cyclic | inclusive | LFU | 0.0000% | 100.0000% | 199680 | 120.190 | 149.586 |
| cyclic | inclusive | Priority | 0.0000% | 100.0000% | 109464 | 120.190 | 233.700 |
| cyclic | exclusive | LRU | 0.0000% | 100.0000% | 199616 | 120.190 | 142.122 |
| cyclic | exclusive | LFU | 0.0000% | 100.0000% | 199616 | 120.190 | 138.719 |
| cyclic | exclusive | Priority | 0.0000% | 100.0000% | 199616 | 120.190 | 239.975 |
| random | inclusive | LRU | 6.2260% | 93.7740% | 191913 | 114.472 | 162.416 |
| random | inclusive | LFU | 6.1110% | 93.8890% | 121847 | 114.584 | 154.629 |
| random | inclusive | Priority | 6.2870% | 93.7130% | 117257 | 114.412 | 256.796 |
| random | exclusive | LRU | 7.8220% | 92.1780% | 190253 | 113.036 | 151.438 |
| random | exclusive | LFU | 7.6560% | 92.3440% | 190522 | 113.194 | 162.887 |
| random | exclusive | Priority | 7.8700% | 92.1300% | 190151 | 112.987 | 248.277 |

## Measured Analysis

The table above contains actual output from this executable. Compare policies within each trace and mode. The same trace and seed are used for every run, so differences come from cache behavior, replacement policy, and mode rather than workload variation.
