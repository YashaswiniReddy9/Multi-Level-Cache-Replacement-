# Multi-Level Cache Replacement and Retrieval Optimization Simulator

A complete C++17, REST-backed web application for simulating inclusive and
exclusive L1/L2 caches with LRU, LFU, and priority-aware replacement.

## Features

- Interactive Bootstrap dashboard and Chart.js analytics.
- C++ simulation engine with `unordered_map`, custom linked recency in LRU,
  `priority_queue` heaps, and an AVL metadata tree.
- READ, WRITE, UPDATE, and INVALIDATE support.
- Trace generation/import/export and 1,000,000-request limit.
- REST API for configuration, stepping, pause/resume/reset, cache snapshots,
  trace operations, comparisons, and reports.
- Known tests, randomized differential tests, and a benchmark executable.

## Folder structure

```text
MultiLevelCacheSimulator/
|-- backend/include/
|-- backend/src/
|-- backend/tests/
|-- frontend/index.html
|-- frontend/pages/
|-- frontend/css/
|-- frontend/js/
|-- data/traces/
|-- data/reports/
|-- docs/
|-- CMakeLists.txt
`-- README.md
```

## Build and run on Windows

Install MinGW-w64/g++ and CMake, restart the terminal, then run:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -I backend/include ^
  backend/src/Cache.cpp backend/src/CacheManager.cpp ^
  backend/src/LRUCache.cpp backend/src/LFUCache.cpp ^
  backend/src/PriorityCache.cpp backend/src/AVLTree.cpp ^
  backend/src/TraceGenerator.cpp backend/src/Simulator.cpp ^
  backend/src/main.cpp -lws2_32 -o cache_server.exe
```

PowerShell continuation is not `^`; use CMake:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\cache_server.exe 8080
```

Open `http://127.0.0.1:8080/`.

Direct g++ command for the server:

```powershell
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/src/main.cpp -lws2_32 -o cache_server.exe
.\cache_server.exe 8080
```

## Tests

```powershell
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/tests/test_lru.cpp -o test_lru.exe
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/tests/test_lfu.cpp -o test_lfu.exe
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/tests/test_priority.cpp -o test_priority.exe
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/tests/test_avl.cpp -o test_avl.exe
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/tests/test_simulator.cpp -o test_simulator.exe

.\test_lru.exe
.\test_lfu.exe
.\test_priority.exe
.\test_avl.exe
.\test_simulator.exe
```

With CMake/CTest:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

## Actual test and benchmark status

The following executables were built and run successfully in this workspace:

```text
test_lru passed
test_lfu passed
test_priority passed
test_avl passed
test_simulator passed
```

The benchmark executable was run with 100,000 requests per trace and seed
2026. It generated actual results in `data/reports/benchmark.csv` and
`data/reports/benchmark_report.md`.

## Benchmark

```powershell
g++ -std=c++17 -O2 -I backend/include backend/src/Cache.cpp backend/src/CacheManager.cpp backend/src/LRUCache.cpp backend/src/LFUCache.cpp backend/src/PriorityCache.cpp backend/src/AVLTree.cpp backend/src/TraceGenerator.cpp backend/src/Simulator.cpp backend/src/benchmark.cpp -o cache_benchmark.exe
.\cache_benchmark.exe 100000 2026
```

This writes actual measurements to `data/reports/benchmark.csv` and
`data/reports/benchmark_report.md`.

## Trace format

CSV with header `operation,block_id,priority,timestamp`. Supported operations
are `R`, `W`, `READ`, and `WRITE`.

```csv
operation,block_id,priority,timestamp
R,12,3,1
W,27,8,2
R,12,3,3
```

See `data/traces/sample.csv`.

## REST endpoints

- `POST /api/simulation/config`
- `POST /api/simulation/start`
- `POST /api/simulation/step`
- `POST /api/simulation/pause`
- `POST /api/simulation/resume`
- `POST /api/simulation/reset`
- `GET /api/simulation/status`
- `GET /api/simulation/metrics`
- `GET /api/cache/l1`
- `GET /api/cache/l2`
- `POST /api/trace/generate`
- `POST /api/trace/import`
- `GET /api/trace/export`
- `GET /api/algorithms/compare`
- `GET /api/report/export`
