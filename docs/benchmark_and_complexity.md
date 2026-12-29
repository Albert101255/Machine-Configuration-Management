# Complexity Analysis & Benchmark Results

## Theoretical Time & Space Complexity

Let `N` be the bounded history capacity (100 in production; 100, 1,000, and 5,000 in the benchmark).

| Operation / Property | Circular Array (Chosen) | Doubly Linked List | Plain Shifting Array |
| --- | --- | --- | --- |
| `push` (not full) | O(1) | O(1) + heap `new` | O(1) |
| `push` (full, evict oldest) | **O(1)** | O(1) + `delete` & `new` | **O(N)** (shifts `N-1` elements) |
| `pop` | O(1) | O(1) + heap `delete` | O(1) |
| `peek` | O(1) | O(1) | O(1) |
| `clear` | O(1) | O(N) (free all nodes) | O(1) |
| Space complexity | O(N) contiguous | O(N) scattered | O(N) contiguous |
| Per-element container overhead (64-bit) | **0 bytes** | **16 bytes** (`prev`, `next`) | 0 bytes |
| Container node heap churn | None (single array allocation) | High (1 `new` + 1 `delete`/push) | None (single array allocation) |

> **String allocation note:** Because `Change` holds `std::string` members (`timestamp_`, `operatorName_`), copying a `Change` can allocate on the heap if a string exceeds the small-string optimization (SSO) buffer.

## Measured Benchmark Results

- **Source data:** `docs/benchmark.csv` (produced by running option 10 in `./machine_config`)
- **Compiler:** `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`
- **Timer:** `std::chrono::steady_clock`, **5 runs per case**, **median reported**
- **Workload:** 20,000 pre-built `Change` objects pushed (created *before* starting the timer), followed by 50 undo/redo cycles × 100 depth
- **Optimization guard:** Popped/peeked values accumulated into `volatile double gBenchmarkSink`
- **Element sizes on this 64-bit Linux host:**
  - `sizeof(Change)` = **176 bytes**
  - `sizeof(DoublyLinkedHistory<Change>::Node)` = **192 bytes** (+16 bytes for `prev` and `next` pointers)
- **Memory note:** Memory values below are **calculated** from `sizeof(container) + capacity * sizeof(element_or_node)`, **not** heap-measured, and **exclude** any heap-allocated `std::string` character buffers inside `Change`.

| Structure | Capacity | Median Push (ms) | Median Cycle (ms) | Calculated Memory (bytes) |
| --- | ---: | ---: | ---: | ---: |
| CircularArray | 100 | 0.5463 | 0.4837 | 17,656 |
| DoublyLinkedList | 100 | 1.0546 | 0.7694 | 19,232 |
| ShiftingArray | 100 | 35.8010 | 0.4291 | 17,640 |
| CircularArray | 1,000 | 0.5708 | 0.4803 | 176,056 |
| DoublyLinkedList | 1,000 | 0.8527 | 0.6972 | 192,032 |
| ShiftingArray | 1,000 | 342.0344 | 0.4335 | 176,040 |
| CircularArray | 5,000 | 0.6703 | 0.4757 | 880,056 |
| DoublyLinkedList | 5,000 | 0.9286 | 0.7012 | 960,032 |
| ShiftingArray | 5,000 | 1,330.1765 | 0.4280 | 880,040 |

## Benchmark Graph

![Machine Configuration Management — History Storage Comparison](benchmark_graph.png)

## Key Observations

1. **Constant-time scaling for CircularArray:** Across a 50× capacity increase (100 → 5,000), `CircularArray` push time stayed nearly flat (**0.546 ms → 0.670 ms**), confirming **O(1)** eviction.
2. **Allocator overhead in DoublyLinkedList:** `DoublyLinkedList` is also **O(1)**, but was **1.4×–1.9× slower** on pushes (`1.055 / 0.546 = 1.93×` at 100; `0.853 / 0.571 = 1.49×` at 1,000; `0.929 / 0.670 = 1.39×` at 5,000) and **1.5×–1.6× slower** on undo/redo cycles (`0.769 / 0.484 = 1.59×` at 100; `0.697 / 0.480 = 1.45×` at 1,000; `0.701 / 0.476 = 1.47×` at 5,000) due to per-node `new`/`delete`, while using **~9% more calculated container memory** (`192` vs `176` bytes per slot, excluding string buffers and allocator metadata).
3. **Linear blow-up in ShiftingArray:** `ShiftingArray` push time grew from **35.80 ms** (cap 100; **65.5×** slower than `CircularArray`) to **342.03 ms** (cap 1,000; **599.2×** slower) to **1,330.18 ms** (cap 5,000; **~1,984×** slower), confirming its **O(N)** eviction cost.
4. **Undo/redo cycles without eviction:** When no eviction occurs during the 100-deep pop/push cycle, both contiguous arrays (`CircularArray` and `ShiftingArray`) perform comparably (~0.43–0.48 ms), ahead of `DoublyLinkedList` (~0.70–0.77 ms).
