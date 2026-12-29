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
| Per-element overhead (64-bit) | **0 bytes** | **16 bytes** (`prev`, `next`) | 0 bytes |
| Runtime heap churn | None (single allocation) | High (1 alloc + 1 free/push) | None (single allocation) |

## Measured Benchmark Results

- **Source data:** `docs/benchmark.csv` (produced by running option 10 in `./q14_app`)
- **Compiler:** `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`
- **Timer:** `std::chrono::steady_clock`, **5 runs per case**, **median reported**
- **Workload:** 20,000 pushes, followed by 50 undo/redo cycles × 100 depth
- **Optimization guard:** Popped/peeked values accumulated into `volatile double gBenchmarkSink`
- **Element sizes on this 64-bit Linux host:**
  - `sizeof(Change)` = **176 bytes**
  - `sizeof(DoublyLinkedHistory<Change>::Node)` = **192 bytes** (+16 bytes for `prev` and `next` pointers)
- **Memory note:** Memory values below are **calculated** from `sizeof(container) + capacity * sizeof(element_or_node)`, **not** heap-measured.

| Structure | Capacity | Median Push (ms) | Median Cycle (ms) | Calculated Memory (bytes) |
| --- | ---: | ---: | ---: | ---: |
| CircularArray | 100 | 1.7261 | 0.4889 | 17,656 |
| DoublyLinkedList | 100 | 3.5052 | 0.8330 | 19,232 |
| ShiftingArray | 100 | 39.7894 | 0.4730 | 17,640 |
| CircularArray | 1,000 | 1.9628 | 0.5378 | 176,056 |
| DoublyLinkedList | 1,000 | 3.4056 | 0.7288 | 192,032 |
| ShiftingArray | 1,000 | 355.3591 | 0.4277 | 176,040 |
| CircularArray | 5,000 | 1.9606 | 0.4791 | 880,056 |
| DoublyLinkedList | 5,000 | 3.0065 | 0.7237 | 960,032 |
| ShiftingArray | 5,000 | 1,344.7449 | 0.4216 | 880,040 |

## Benchmark Graph

![Q14 History Storage Comparison](benchmark_graph.png)

## Key Observations

1. **Constant-time scaling for CircularArray:** Across a 50× capacity increase (100 → 5,000), `CircularArray` push time stayed virtually flat (**1.73 ms → 1.96 ms**), confirming **O(1)** eviction.
2. **Allocator overhead in DoublyLinkedList:** `DoublyLinkedList` is also **O(1)**, but was **1.5×–2.0× slower** on pushes and **1.4×–1.7× slower** on undo/redo cycles due to per-node `new`/`delete`, while using **~9% more calculated memory** (`192` vs `176` bytes per slot) even before counting allocator metadata.
3. **Linear blow-up in ShiftingArray:** `ShiftingArray` push time grew from **39.79 ms** (cap 100) to **355.36 ms** (cap 1,000) to **1,344.74 ms** (cap 5,000) — **~686× slower** than `CircularArray` at capacity 5,000 — confirming its **O(N)** eviction cost.
4. **Undo/redo cycles without eviction:** When no eviction occurs during the 100-deep pop/push cycle, both contiguous arrays (`CircularArray` and `ShiftingArray`) perform comparably (~0.42–0.54 ms), slightly ahead of `DoublyLinkedList` (~0.72–0.83 ms).
