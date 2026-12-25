#include "Simulator.h"
#include "TraceGenerator.h"
#include <cassert>
#include <iostream>
#include <random>

int main() {
    SimulationConfig config;
    config.l1_capacity = 2;
    config.l2_capacity = 4;
    config.mode = CacheMode::Inclusive;
    Simulator simulator;
    simulator.configure(config);
    std::vector<TraceRequest> trace{
        {1,'R',1,1},{1,'R',1,2},{2,'R',2,3},
        {3,'W',3,4},{1,'R',1,5}
    };
    simulator.load_trace(trace);
    simulator.start();
    while (simulator.step()) {}
    const Metrics& metrics = simulator.metrics();
    assert(metrics.total_requests == 5);
    assert(metrics.l1.hits == 1);
    assert(metrics.write_operations == 1);
    assert(metrics.main_memory_accesses == 3);
    assert(metrics.simulated_cost == 411);
    assert(simulator.invalidate(1));
    assert(!simulator.invalidate(999));

    SimulationConfig update_config;
    update_config.l1_capacity = 2;
    update_config.l2_capacity = 4;
    Simulator update;
    update.configure(update_config);
    update.load_trace({{7,'U',4,1}});
    update.start();
    assert(update.step());
    assert(update.metrics().write_operations == 1);
    assert(update.metrics().simulated_cost == 200);
    assert(update.l1_snapshot().size() == 1);
    assert(update.l1_snapshot()[0].dirty);

    simulator.configure(config);
    auto random_trace = TraceGenerator::generate(
        TraceKind::Random, 5000, 80, 0.2, 8, 12345);
    for (ReplacementPolicy policy : {ReplacementPolicy::LRU,
                                     ReplacementPolicy::LFU,
                                     ReplacementPolicy::Priority}) {
        for (CacheMode mode : {CacheMode::Inclusive, CacheMode::Exclusive}) {
            config.l1_policy = policy;
            config.l2_policy = policy;
            config.mode = mode;
            Simulator test;
            test.configure(config);
            test.load_trace(random_trace);
            test.start();
            while (test.step()) {}
            assert(test.metrics().total_requests == 5000);
            assert(test.l1_snapshot().size() <= config.l1_capacity);
            assert(test.l2_snapshot().size() <= config.l2_capacity);
            if (mode == CacheMode::Exclusive) {
                for (const CacheEntry& l1_entry : test.l1_snapshot()) {
                    for (const CacheEntry& l2_entry : test.l2_snapshot()) {
                        assert(l1_entry.block_id != l2_entry.block_id);
                    }
                }
            }
        }
    }
    std::cout << "test_simulator passed\n";
}
