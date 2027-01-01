# Technical Report — Machine Configuration Management

- **Student Name:** Abraham Albert R
- **Register Number:** 310625104601
- **Section:** C
- **Project:** Machine Configuration Management (Industrial Controls)

---

## 1. Problem Statement

Industrial control operators regularly tune machine setpoints—**speed (`SPD`)**, **torque (`TRQ`)**, **pressure (`PRS`)**, and **temperature (`TMP`)**. Every adjustment must be checked against safe operating limits, logged with timestamp and operator identity, and made reversible via **multi-level undo and redo** while bounding memory to the **last 100 changes**. The system must also support saving and atomically restoring configurations, importing historical CSV batches, and evaluating competing history storage data structures.

---

## 2. Requirements & Explicit Design Assumptions

### Functional Requirements
1. Display the current machine configuration.
2. Validate all parameter limits before applying any change.
3. Record modifications with parameter ID, old/new values, timestamp, and operator.
4. Support multiple undo and redo operations.
5. Clear redo history after a new valid change.
6. Retain the last 100 changes (evicting the oldest when full).
7. Save and restore a saved configuration.

### Design Assumptions (Where the Prompt Is Silent)
1. **Single machine, four parameters** with inclusive limits kept in one place (`src/Parameter.cpp`):
   - `SPD` (Speed): `0` to `3000` rpm, default `1500`
   - `TRQ` (Torque): `0` to `500` Nm, default `200`
   - `PRS` (Pressure): `0` to `10` bar, default `5`
   - `TMP` (Temperature): `20` to `250` deg C, default `80`
2. **Atomic `Change` record:** Stores timestamp, operator name, action type (`SET`, `UNDO`, `REDO`, `RESTORE`), and up to 4 `(parameter ID, old value, new value)` deltas in a fixed `std::array<ParamDelta, 4>`. This avoids a dynamic delta list and allows `RESTORE` to be undone in one step. Because `timestamp` and `operatorName` are `std::string`, copying a `Change` can allocate on the heap if a string exceeds the small-string optimization (SSO) buffer.
3. **Bounded circular stacks:** Undo and redo are separate instances of `CircularStack<Change>` with capacity 100. Pushing onto a full undo stack overwrites the oldest change in **O(1)**.
4. **Redo clearing rule:** Only a **successful** new change (`SET` or `RESTORE`) clears the redo stack. Any rejected change leaves values, undo, redo, and the revision log untouched.
5. **Separate bounded circular log:** `RevisionLog` is an independent 100-entry circular log recording `SET`, `UNDO`, `REDO`, and `RESTORE` events. Undo never deletes from this log; it records an `UNDO` audit entry, and once 100 events are stored, new events overwrite the oldest entry.
6. **Atomic restore (`data/saved_config.csv`):** All four rows are parsed and validated first. If the file is missing, corrupt, incomplete, or out of range, nothing is applied and redo is preserved. If valid and different from current state, all changed parameters are applied as one `RESTORE` change.
7. **Rejection policy:** Unknown parameter ID, non-numeric text, `NaN`/`Inf`, out-of-range values, empty/whitespace operator names, no-op changes (equal to current value), and undo/redo on empty history are all rejected cleanly. Invalid menu input never crashes the program.
8. **CSV import (`data/changes.csv`):** Columns are `parameter_id,old_value,new_value,timestamp,operator`. Any row whose `old_value` does not match the current value (or fails validation) is rejected with its row number, and processing continues.
9. **Floating-point equality:** Compared with tolerance `1e-9` via `Validation::nearlyEqual`. Range checks are exact inclusive comparisons after `std::isfinite`.

---

## 3. Data Structures & Justification

No STL adapter/list containers (`std::stack`, `std::deque`, `std::list`, `std::queue`) are used. Three custom bounded history structures sharing the same interface were evaluated:

### A. Circular Array Stack (`CircularStack<T>`) — **Chosen**
A fixed-capacity `std::vector<T>` allocated once at construction, tracked with `head_` (index of oldest element) and `count_` (number of live elements). The newest element (top) is always at `(head_ + count_ - 1) % capacity_`. When full, `push` overwrites `buffer_[head_]` and advances `head_ = (head_ + 1) % capacity_`.
- **Strengths:** Strict **O(1)** push/pop/peek/clear/eviction, no per-push container node heap allocation, 0 bytes of pointer overhead, best CPU cache locality, simple modular arithmetic. (Copying `Change` objects can still allocate on the heap if their `std::string` members exceed SSO.)

### B. Doubly Linked List (`DoublyLinkedHistory<T>`)
Heap-allocated `Node { T data; Node* prev; Node* next; }` objects chained from `head_` (oldest) to `tail_` (newest). On full push, `head_` is deleted and a new node is appended at `tail_`.
- **Weaknesses:** Per-push `new`/`delete` overhead, **16 extra bytes per node** on 64-bit platforms (`prev` + `next` pointers), and poor cache locality.

### C. Plain Shifting Array (`ShiftingArrayHistory<T>`)
Contiguous array keeping oldest at index `0` and newest at `count_ - 1`. When full, every element shifts left by one slot.
- **Weaknesses:** Eviction costs **O(N)** time per push, which degrades sharply as capacity increases.

---

## 4. Architecture & Key Algorithms

Each class lives in its own header (`include/`) and source file (`src/`), except the header-only template `CircularStack.hpp`:

- **`Parameter`:** Centralizes IDs, units, inclusive limits, and defaults.
- **`Change`:** Stores one action with up to 4 `ParamDelta` entries.
- **`CircularStack<T>`:** Bounded O(1) ring-based stack (used for undo and redo).
- **`RevisionLog`:** Bounded 100-entry circular log for audit history (undo never deletes from it; oldest entries overwrite at capacity).
- **`Validation`:** Finite decimal double parsing (`strtod` + explicit hex rejection + `isfinite` + trailing-character check), strict `YYYY-MM-DD HH:MM:SS` calendar timestamp checks, operator checks, inclusive limit checks, and full-config validation.
- **`ConfigManager`:** Coordinates parameter values, undo/redo stacks, and revision log.
- **`CsvHandler`:** Save/restore config CSV and sequential `changes.csv` import.
- **`ReportGenerator`:** Formats configuration tables, revision history, and exports `docs/exported_report.txt`.
- **`Benchmark`:** Implements `DoublyLinkedHistory` and `ShiftingArrayHistory`, runs the 5-trial median benchmark, and writes `docs/benchmark.csv`.
- **`main.cpp`:** 11-option interactive CLI loop with exception-safe line-based input parsing.

### Core Pseudocode

```text
CLASS CircularStack<T>(capacity):
    buffer[0..capacity-1], head = 0, count = 0

    FUNCTION push(value):
        IF count < capacity:
            buffer[(head + count) MOD capacity] = value
            count = count + 1
        ELSE:                                // full: overwrite oldest at head
            buffer[head] = value
            head = (head + 1) MOD capacity

    FUNCTION pop(outValue) -> bool:
        IF count == 0: RETURN false
        outValue = buffer[(head + count - 1) MOD capacity]
        count = count - 1
        RETURN true

    FUNCTION clear(): head = 0; count = 0

FUNCTION setParameter(paramId, newValue, operatorName, timestamp):
    IF validateChange(paramId, newValue, current[paramId], operatorName) fails:
        RETURN error                         // state and redoStack untouched
    change = Change(timestamp, operatorName, SET, [(paramId, current[paramId], newValue)])
    current[paramId] = newValue
    undoStack.push(change)
    redoStack.clear()                        // cleared only after a valid change
    revisionLog.record(change)

FUNCTION undo(operatorName, timestamp):
    IF undoStack.isEmpty(): RETURN error
    undoStack.pop(change)
    FOR each (paramId, oldVal, _) in change.deltas: current[paramId] = oldVal
    redoStack.push(change)
    revisionLog.record(Change(timestamp, operatorName, UNDO, change.deltas))

FUNCTION redo(operatorName, timestamp):
    IF redoStack.isEmpty(): RETURN error
    redoStack.pop(change)
    FOR each (paramId, _, newVal) in change.deltas: current[paramId] = newVal
    undoStack.push(change)
    revisionLog.record(Change(timestamp, operatorName, REDO, change.deltas))

FUNCTION restoreConfig(newValues[4], operatorName, timestamp):
    validate ALL four values first; collect changed deltas (if invalid or none, return error)
    FOR each (paramId, _, newVal) in deltas: current[paramId] = newVal
    change = Change(timestamp, operatorName, RESTORE, deltas)
    undoStack.push(change); redoStack.clear(); revisionLog.record(change)
```

---

## 5. Dataset & Testing Summary

### Seeded Dataset (`data/changes.csv`)
Generated with a fixed seed: **250 rows** consisting of **243 valid, sequential rows** (each `old_value` matching the running state) and **7 deliberately invalid rows** (unknown ID `VOL`, `SPD > 3000`, non-numeric `abc`, mismatched `old_value`, empty operator, `NaN`, and `TMP < 20`). Importing it applies 243 changes, rejects all 7 invalid rows with exact row numbers, retains the last 100 changes, and visibly evicts **143** older changes.

### Automated Tests (`tests/test_main.cpp`)
All **17 plain-`assert` tests** pass under both `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic` (zero warnings) and `-fsanitize=address,undefined` (zero memory leaks, zero undefined behavior).

| # | Test Function | Category | Scenario / Input | Expected & Actual Result | Status |
| --- | --- | --- | --- | --- | --- |
| 1 | `testCircularStackEmpty` | Empty | `peek`/`pop` on fresh `CircularStack(5)` | Returned `false`, `size()==0` | PASS |
| 2 | `testCircularStackPushPopLifo` | Normal | Push `10, 20, 30`; `peek`, `pop` all | `peek==30`; popped `30, 20, 10` | PASS |
| 3 | `testCircularStackWrapAround` | Wrap-around | Cap 4; push `1..15`, pop 2, push `16, 17` | Evicted 11; exact LIFO order | PASS |
| 4 | `testUndoRedoEmptyHistory` | Empty | `undo`/`redo` on fresh `ConfigManager` | Rejected; defaults preserved | PASS |
| 5 | `testChangeUndoRedoExact` | Normal | Set `SPD=1800`, `undo`, `redo` | `1800 -> 1500 -> 1800`; log size 3 | PASS |
| 6 | `testNewChangeClearsRedo` | Redo rule | Undo `TRQ`, set `220`, then `redo` | `redoCount==0`; `redo` rejected | PASS |
| 7 | `testRejectedChangeKeepsRedo` | Invalid | Unknown ID, `10.1`, `-0.1`, `NaN`, `Inf`, blank op, no-op, hex (`0x10`) | All rejected; redo preserved | PASS |
| 8 | `testBoundariesAllParameters` | Boundary | Exact `min`/`max` and `±0.001` outside for all 4 params | Exact accepted; outside rejected | PASS |
| 9 | `testEviction100And101` | Boundary | Push 101 `SPD` changes, undo all | 1 evicted; 100 undos back to `1001.0` | PASS |
| 10 | `testMultipleWrapAroundsConfig` | Wrap-around | Push 350 `SPD` changes, undo all | 250 evicted; 100 undos to `750.0` | PASS |
| 11 | `testAtomicRestoreOneUndo` | Restore | Invalid restore, then 4-param restore + 1 `undo` | Invalid ignored; 1 undo reverts all 4 | PASS |
| 12 | `testStress100kConfig` | Stress | 100,000 `SPD` changes + 100 undos | 99,900 evicted; 0 leaks under ASan/UBSan | PASS |
| 13 | `testSaveRestoreAndOneUndo` | File I/O | Save/restore `1234.567891`, `5.00001` | Exact round-trip; no-op rejected | PASS |
| 14 | `testCorruptAndMissingSavedFile` | Invalid | Missing, out-of-range, incomplete CSV | Rejected; state & redo preserved | PASS |
| 15 | `testImportChangesCsv` | CSV import | Import 250-row `data/changes.csv` | 243 applied, 7 rejected, 143 evicted | PASS |
| 16 | `testBenchmarkAlternativeStructures` | Benchmark | Push `1..7` into DLL & ShiftingArray (cap 3) | Both popped `7, 6, 5`, then empty | PASS |
| 17 | `testTimestampValidationAndCsvImport` | Invalid/CSV | Bad format/date/time timestamps + valid row | Rows 2–4 rejected; row 5 applied | PASS |

---

## 6. Time & Space Complexity

Let `N` be the bounded history capacity (`100` in production; `100`, `1,000`, and `5,000` in the benchmark).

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

---

## 7. Performance Evaluation

Compiled with `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`, timed with `std::chrono::steady_clock` (5 runs per case, median reported), workload: **20,000 pre-built `Change` objects** pushed (created before starting the timer) followed by **50 undo/redo cycles × 100 depth**. Memory is **calculated** from `sizeof(Change) = 176 bytes` and `sizeof(Node) = 192 bytes`, **not** heap-measured, and **excludes** any heap-allocated `std::string` character buffers inside `Change`.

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

![Benchmark graph](benchmark_graph.png)

Side-by-side log-scale push time, undo/redo cycle time, and calculated memory comparison.

---

## 8. Conclusion

The **circular array stack** is the clear engineering winner for bounded industrial undo/redo history:
1. It stays **O(1)** on every operation—including eviction at capacity—holding steady at ~0.55–0.67 ms for 20,000 pushes across capacities 100 to 5,000.
2. It beats the doubly linked list on both speed (1.4×–1.9× faster pushes, 1.5×–1.6× faster cycles) and container memory footprint (no `prev`/`next` pointers or node allocator overhead; excluding `std::string` heap buffers).
3. It avoids the plain shifting array's **O(N)** collapse (**~1,984× faster** at capacity 5,000).
4. Its modular index math (`(head_ + count_ - 1) % capacity_`) is concise, deterministic, and leak-free.
