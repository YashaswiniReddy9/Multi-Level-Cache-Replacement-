#include "Simulator.h"
#include "TraceGenerator.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    std::size_t count = 100000;
    std::uint32_t seed = 2026;
    if (argc > 1) count = std::stoull(argv[1]);
    if (argc > 2) seed = static_cast<std::uint32_t>(std::stoul(argv[2]));
    if (count > 1000000) {
        std::cerr << "count must not exceed 1,000,000\n";
        return 1;
    }

    std::filesystem::create_directories("data/reports");
    std::ofstream csv("data/reports/benchmark.csv");
    csv << "trace,mode,policy,l1Hits,l1Misses,l2Hits,l2Misses,mainMemoryAccesses,"
           "hitRatio,missRatio,evictions,averageAccessCost,executionTimeMs\n";
    std::ostringstream table;
    table << "# Measured Benchmark Report\n\n"
          << "Requests per trace: " << count << "\n\n"
          << "Seed: " << seed << "\n\n"
          << "L1 capacity: 64; L2 capacity: 256; L1 cost: 1; L2 cost: 10; "
             "main-memory cost: 100; write cost: 100.\n\n"
          << "| Trace | Mode | Policy | Hit ratio | Miss ratio | Evictions | "
             "Average cost | Time (ms) |\n"
          << "|---|---|---|---:|---:|---:|---:|---:|\n";

    TraceKind kinds[] = {TraceKind::Locality, TraceKind::Scan,
                         TraceKind::Cyclic, TraceKind::Random};
    ReplacementPolicy policies[] = {ReplacementPolicy::LRU,
                                    ReplacementPolicy::LFU,
                                    ReplacementPolicy::Priority};
    for (TraceKind kind : kinds) {
        std::string kind_name;
        if (kind == TraceKind::Locality) kind_name = "locality";
        else if (kind == TraceKind::Scan) kind_name = "scan";
        else if (kind == TraceKind::Cyclic) kind_name = "cyclic";
        else kind_name = "random";
        auto trace = TraceGenerator::generate(kind, count, 4096, 0.2, 10, seed);
        for (CacheMode mode : {CacheMode::Inclusive, CacheMode::Exclusive}) {
            for (ReplacementPolicy policy : policies) {
                SimulationConfig config;
                config.l1_capacity = 64;
                config.l2_capacity = 256;
                config.mode = mode;
                config.l1_policy = policy;
                config.l2_policy = policy;
                Simulator simulator;
                simulator.configure(config);
                simulator.load_trace(trace);
                simulator.start();
                auto started = std::chrono::steady_clock::now();
                while (simulator.step()) {}
                auto elapsed = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - started).count();
                const Metrics& metrics = simulator.metrics();
                double hit = metrics.total_requests
                    ? static_cast<double>(metrics.l1.hits + metrics.l2.hits) /
                      metrics.total_requests : 0.0;
                double miss = 1.0 - hit;
                double average = metrics.total_requests
                    ? static_cast<double>(metrics.simulated_cost) /
                      metrics.total_requests : 0.0;
                std::uint64_t evictions =
                    metrics.l1_evictions + metrics.l2_evictions;
                std::string mode_name =
                    mode == CacheMode::Inclusive ? "inclusive" : "exclusive";
                std::string policy_name =
                    policy == ReplacementPolicy::LRU ? "LRU" :
                    policy == ReplacementPolicy::LFU ? "LFU" : "Priority";
                csv << kind_name << ',' << mode_name << ',' << policy_name << ','
                    << metrics.l1.hits << ',' << metrics.l1.misses << ','
                    << metrics.l2.hits << ',' << metrics.l2.misses << ','
                    << metrics.main_memory_accesses << ','
                    << std::fixed << std::setprecision(6) << hit << ','
                    << miss << ',' << evictions << ',' << average << ','
                    << elapsed << '\n';
                table << "| " << kind_name << " | " << mode_name << " | "
                      << policy_name << " | " << std::fixed << std::setprecision(4)
                      << (hit * 100.0) << "% | " << (miss * 100.0) << "% | "
                      << evictions << " | " << std::setprecision(3) << average
                      << " | " << std::setprecision(3) << elapsed << " |\n";
            }
        }
    }
    csv.close();
    table << "\n## Measured Analysis\n\n"
          << "The table above contains actual output from this executable. "
             "Compare policies within each trace and mode. The same trace and seed "
             "are used for every run, so differences come from cache behavior, "
             "replacement policy, and mode rather than workload variation.\n";
    std::ofstream report("data/reports/benchmark_report.md");
    report << table.str();
    std::cout << "Wrote data/reports/benchmark.csv and "
                 "data/reports/benchmark_report.md\n";
}
