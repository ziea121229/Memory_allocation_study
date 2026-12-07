# Memory Allocation & CPU Cache Performance Study

A small C++20 benchmark comparing:

1. `std::vector<int>` — contiguous storage.
2. `std::list<int>` — node-based linked storage.
3. `ArenaList` — a singly linked list whose nodes are allocated from a fixed-size arena.

The benchmark measures traversal and insertion workloads, validates results, and prints CSV-friendly output. A separate Linux script runs the program under `perf stat` to collect hardware cache counters.

> **Important:** This project does not include fabricated performance results. Run it on your own machine and report the measurements produced there. Results vary by CPU, compiler, kernel, memory configuration, and workload.

## Project structure

```text
memory_allocator_cache_study/
├── CMakeLists.txt
├── README.md
├── src/
│   └── benchmark.cpp
└── scripts/
    └── run_perf.sh
```

## Requirements

- C++20 compiler (GCC 11+ or Clang 14+ recommended)
- CMake 3.16+
- Linux for hardware-counter measurements with `perf`
- `perf` permissions and CPU support for the requested counters

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Run the benchmark

```bash
./build/memory_bench 1000000 5
```

Arguments:

- First: number of elements (default `1,000,000`)
- Second: number of repetitions (default `5`)

The program prints CSV rows with the median timing in nanoseconds. It reports:

- Sequential traversal of all elements.
- Building/inserting elements one at a time.
- A checksum to help ensure the traversal is not optimized away.

For more stable measurements, close other CPU-intensive programs, use the same machine and build settings for every run, and repeat the benchmark.

## Measure cache behavior with perf (Linux)

```bash
chmod +x scripts/run_perf.sh
./scripts/run_perf.sh 1000000 5
```

The script runs the benchmark separately under `perf stat` for each container and records available cache-related counters. It also saves output in `perf-results/`.

If `perf` reports permission errors, check your Linux distribution's `kernel.perf_event_paranoid` setting or run with appropriate privileges. Do not change system-wide security settings on a shared machine without permission.

Useful manual command:

```bash
perf stat -r 5 \
  -e cycles,instructions,cache-references,cache-misses \
  ./build/memory_bench 1000000 1
```

Some processors expose more detailed events, such as L1 data-cache and last-level-cache misses, but event names and availability vary. Check:

```bash
perf list
```

`cache-misses` is commonly a last-level-cache-related generic event, not a guaranteed count of every cache level. State exactly which event names you used in your report.

## Methodology and interpretation

- `std::vector` stores elements contiguously, which usually improves spatial locality during sequential traversal.
- `std::list` stores each element in a separately allocated node. Traversal follows pointers, which can cause more cache misses and less predictable memory access.
- `ArenaList` still uses linked nodes, but obtains node memory from a contiguous arena. This can reduce per-node allocation overhead and improve node placement. It does **not** make list traversal equivalent to vector traversal: pointer chasing remains.
- The insertion test measures construction by appending/inserting N elements. It is not a random middle-insertion test. `vector` may reallocate as it grows; `list` and the arena list have different allocation costs.
- The arena is sized up front, so its allocation cost is not included in the per-node insertion loop. The vector and list also have their normal container allocation behavior.

For a fairer extension, add a second vector test with `reserve(N)` and report both reserved and unreserved vector construction.

## Resume-ready result template

Fill in only after running the benchmark:

> Benchmarked `std::vector`, `std::list`, and a custom arena-backed linked list in C++20; measured traversal/insertion latency and hardware cache events with Linux `perf`. Sequential vector traversal was **[X]% faster** than **[comparison]**, with **[Y]** measured **[event]**.

Calculate speedup as:

```text
speedup = comparison_time / vector_time
percent_faster = (comparison_time / vector_time - 1) * 100
```

Keep compiler version, CPU model, element count, repetitions, and exact `perf` event names with your results.
