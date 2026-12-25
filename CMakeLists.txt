cmake_minimum_required(VERSION 3.16)
project(MultiLevelCacheSimulator LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(backend/include)

add_library(cache_core
    backend/src/Cache.cpp
    backend/src/CacheManager.cpp
    backend/src/LRUCache.cpp
    backend/src/LFUCache.cpp
    backend/src/PriorityCache.cpp
    backend/src/AVLTree.cpp
    backend/src/TraceGenerator.cpp
    backend/src/Simulator.cpp
)

add_executable(cache_server backend/src/main.cpp)
target_link_libraries(cache_server PRIVATE cache_core)

if(WIN32)
    target_link_libraries(cache_server PRIVATE ws2_32)
endif()

enable_testing()
add_executable(test_lru backend/tests/test_lru.cpp)
target_link_libraries(test_lru PRIVATE cache_core)
add_test(NAME test_lru COMMAND test_lru)

add_executable(test_lfu backend/tests/test_lfu.cpp)
target_link_libraries(test_lfu PRIVATE cache_core)
add_test(NAME test_lfu COMMAND test_lfu)

add_executable(test_priority backend/tests/test_priority.cpp)
target_link_libraries(test_priority PRIVATE cache_core)
add_test(NAME test_priority COMMAND test_priority)

add_executable(test_avl backend/tests/test_avl.cpp)
target_link_libraries(test_avl PRIVATE cache_core)
add_test(NAME test_avl COMMAND test_avl)

add_executable(test_simulator backend/tests/test_simulator.cpp)
target_link_libraries(test_simulator PRIVATE cache_core)
add_test(NAME test_simulator COMMAND test_simulator)

add_executable(cache_benchmark backend/src/benchmark.cpp)
target_link_libraries(cache_benchmark PRIVATE cache_core)
