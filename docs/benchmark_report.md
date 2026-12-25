# Benchmark Report

The benchmark executable was run on this machine with:

- 100,000 requests per trace
- Seed 2026
- Address range 4096
- Write ratio 20%
- L1 64, L2 256
- L1 policy and L2 policy changed together for each policy run
- L1 cost 1, L2 cost 10, memory cost 100, write cost 100

Actual output is stored in [benchmark.csv](../data/reports/benchmark.csv).
The complete measured table is in
[benchmark_report.md](../data/reports/benchmark_report.md).

This machine's measured locality-heavy result was strongest for LFU in both
modes: 41.176% hit ratio inclusive and 51.362% exclusive. LRU was next.
Scan-heavy and cyclic workloads at address range 4096 had 0% cache hits because
they exceeded the combined cache reuse interval. Random workloads were roughly
6–8% overall hit ratio. Priority was slowest in measured execution time,
while LFU had the lowest locality-inclusive cost.
