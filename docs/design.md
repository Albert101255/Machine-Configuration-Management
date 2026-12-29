# Q14 Machine Configuration Management — Design Document & Pseudocode

- **Course:** Data Structures Using C++ (C++17)
- **Project:** Q14 — Machine Configuration Management
- **Student:** Abraham Albert R
- **Register No.:** 310625104601
- **Phase:** Design & Pseudocode (implemented in `include/` and `src/`)

---

## 1. Problem Overview & Requirements

**Domain:** Industrial controls. Operators adjust four machine setpoints: **speed**, **torque**, **pressure**, and **temperature**.

**Input Data:**
- Parameter ID
- Old value and new value
- Timestamp
- Operator name

**Required Functions:**
1. Display the current machine configuration
2. Validate parameter limits
3. Record modifications
4. Support multiple undo and redo operations
5. Clear redo history after a new (valid) change
6. Retain the last 100 changes
7. Restore a saved configuration

**Expected Output:**
- Current machine configuration
- Revision history

**Performance Evaluation:**
- Compare three bounded history storage structures (circular array, doubly linked list, plain shifting array) at capacities 100, 1,000, and 5,000 under 20,000 pushes and repeated undo/redo cycles using `std::chrono::steady_clock` (5 runs each, median reported).

**Testing Scope:**
- Normal cases, empty/invalid cases, boundary cases, wrap-around/eviction cases, save/restore cases, and a 100,000-change stress test.

**Implementation Constraints (Hard Rules):**
- Custom history data structures only — **do not use** `std::stack`, `std::deque`, `std::list`, or `std::queue`.
- Allowed standard library headers: `std::array`, `std::vector`, `std::string`, `<fstream>`, `<chrono>` (plus standard I/O, math/limits, formatting helpers).
- One header (`.hpp`) and one source (`.cpp`) file per class (template class `CircularStack` may stay header-only).
- Compile cleanly with `-std=c++17 -O2 -Wall -Wextra -Wpedantic` (zero warnings) and pass `-fsanitize=address,undefined` with zero leaks or UB.
- No invented benchmark numbers, test outputs, or results; every reported figure must come from actual program execution.

---

## 2. Design Assumptions

Where the problem statement is silent, the following assumptions are made and kept consistent across the codebase:

1. **Single Machine, Four Parameters (Single Source of Truth):**
   Limits are **inclusive** and defined in one place (`Parameter` metadata table):

   | ID | Name | Unit | Min | Max | Default |
   | --- | --- | --- | ---: | ---: | ---: |
   | `SPD` | Speed | rpm | 0 | 3000 | 1500 |
   | `TRQ` | Torque | Nm | 0 | 500 | 200 |
   | `PRS` | Pressure | bar | 0 | 10 | 5 |
   | `TMP` | Temperature | deg C | 20 | 250 | 80 |

2. **Unit of Undo/Redo (`Change`):**
   A `Change` represents one user action containing:
   - `timestamp` (string)
   - `operatorName` (string)
   - `actionType` (`SET`, `UNDO`, `REDO`, `RESTORE`)
   - Up to 4 `ParamDelta` entries (`parameterId`, `oldValue`, `newValue`) and `entryCount` (`1..4`).
   Storing up to 4 entries in a fixed `std::array<ParamDelta, 4>` avoids a dynamic delta list and lets a `RESTORE` bundle all changed parameters into a single undoable step. Note: `timestamp` and `operatorName` are `std::string`, so copying a `Change` can still allocate on the heap if a string exceeds the small-string optimization (SSO) buffer.

3. **Bounded Undo & Redo Stacks (Capacity = 100):**
   Both undo and redo stacks are instances of `CircularStack<Change>` with capacity `100`.
   - When the undo stack is full, pushing a new `Change` **overwrites the oldest change** in O(1) time.
   - `undo` pops from undo, applies each entry's `oldValue`, and pushes the `Change` onto redo.
   - `redo` pops from redo, applies each entry's `newValue`, and pushes the `Change` back onto undo.

4. **Redo Clearing Policy:**
   - Any **successful** new change (`SET` or `RESTORE` that changes at least one value) clears the redo stack.
   - Any **rejected** change leaves configuration, undo stack, redo stack, and revision log completely untouched.

5. **Revision Log (Separate Bounded Circular Log):**
   - Capacity: 100 most recent events (`SET`, `UNDO`, `REDO`, `RESTORE`), storing timestamp, operator, action type, and summary/entries.
   - **Undo never deletes from the revision log**; instead, undo and redo append their own audit events. Once the 100-entry capacity is full, new events overwrite the oldest entry.

6. **Save & Atomic Restore (`data/saved_config.csv`):**
   - Save writes the four current parameter values to `data/saved_config.csv`.
   - Restore reads and validates **all four** values first. If the file is missing, corrupt, incomplete, or has any invalid/out-of-range value, nothing is applied and redo is preserved.
   - If valid, all parameters that differ from current values are applied as **one `Change`** (`RESTORE`), so a single undo reverses the entire restore. If the saved config already matches the current config, it is treated as a no-op (does not push an empty change or clear redo).

7. **Rejection Rules:**
   The following inputs are rejected with a clear message:
   - Unknown parameter ID
   - Non-numeric value text
   - `NaN` or `Inf` (`+/-infinity`)
   - Value outside `[min, max]` (limits are inclusive)
   - Empty (or whitespace-only) operator name
   - New value equal to current value (no-op)
   - Undo on empty undo stack, or redo on empty redo stack
   - Invalid menu input (must recover safely and never crash)

8. **CSV Import (`data/changes.csv`):**
   - Columns: `parameter_id,old_value,new_value,timestamp,operator`
   - Rows are processed sequentially. If a row fails validation or its `old_value` does not match the current value of that parameter, the row is rejected, its row number and reason are reported, and import continues with the next row.

9. **Floating-Point Equality:**
   - Values are stored as `double`. Equality checks use a small tolerance (`1e-9`) or exact check for boundary comparisons (note: exact inclusive check `val >= min && val <= max` after verifying `std::isfinite(val)`).

---

## 3. Candidate Data Structures & Justification

All three candidates implement the same bounded history interface: `push(item)`, `pop(outItem)`, `peek(outItem)`, `clear()`, `size()`, `capacity()`, `isEmpty()`, `isFull()`.

### Candidate A: Circular Array Stack (**Chosen**)
- Contiguous `std::vector<T>` allocated once to `capacity` in the constructor.
- Maintains `head` (index of the oldest element), `count` (number of stored elements), and derives `top` as `(head + count - 1) % capacity`.
- When full, `push` writes at `head` and advances `head = (head + 1) % capacity`, overwriting the oldest element in **O(1)** time.

### Candidate B: Doubly Linked List
- Dynamically allocates a `Node { T data; Node* prev; Node* next; }` per `push`.
- Maintains `head` (oldest) and `tail` (newest).
- When full, drops `head` (`delete`), adjusts pointers, and appends new `tail` (`new`).
- Achieves **O(1)** push/pop, but pays heap allocation overhead and **16 extra bytes per node** on 64-bit systems (`prev` + `next` pointers), plus poor CPU cache locality.

### Candidate C: Plain Shifting Array
- Contiguous `std::vector<T>` of size `capacity`, storing oldest at index `0` and newest at index `count - 1`.
- Before full, `push` is O(1).
- Once full, `push` must shift indices `1 .. capacity-1` left by one slot (`data[i - 1] = data[i]`), making every push **O(N)** where `N = capacity`.

### Theoretical Complexity Comparison

| Operation / Metric | A. Circular Array (Chosen) | B. Doubly Linked List | C. Plain Shifting Array |
| --- | --- | --- | --- |
| `push` (not full) | O(1) | O(1) (with heap alloc) | O(1) |
| `push` (full, evict oldest) | **O(1)** | O(1) (free + alloc) | **O(N)** |
| `pop` | O(1) | O(1) (with heap free) | O(1) |
| `peek` | O(1) | O(1) | O(1) |
| `clear` | O(1) | O(N) (free all nodes) | O(1) |
| `size` / `isEmpty` / `isFull` | O(1) | O(1) | O(1) |
| Per-element overhead (64-bit) | 0 bytes | 16 bytes (2 pointers) + allocator overhead | 0 bytes |
| Heap allocations per push/pop | 0 | 1 `new` / 1 `delete` | 0 |
| Cache locality | High (contiguous) | Low (scattered nodes) | High (contiguous) |

*(See `docs/benchmark_and_complexity.md` for the measured results.)*

### Why Circular Array Is Chosen
1. **Guaranteed O(1) worst-case** for every operation — including eviction when the 100-item limit is reached.
2. **No per-push container node allocation:** The circular array storage is allocated once at startup, avoiding node wrapper fragmentation. (Copying `Change` objects can still allocate on the heap if their `std::string` members exceed SSO.)
3. **Minimal memory footprint and best cache locality**, which matters both in embedded/industrial controllers and in tight undo/redo workloads.
4. **Simple index arithmetic** (`(index + 1) % capacity` and `(index - 1 + capacity) % capacity`) that is easy to verify and explain in a viva.

### Circular Array Wrap-Around Visual (Example: Capacity = 4)

```text
Push A, B, C, D:
  index:   0   1   2   3
  slots: [ A | B | C | D ]    head = 0, count = 4  (top = (0 + 4 - 1) % 4 = 3 -> D)

Push E (full -> overwrite slot at head = 0, advance head):
  index:   0   1   2   3
  slots: [ E | B | C | D ]    head = 1, count = 4  (top = (1 + 4 - 1) % 4 = 0 -> E)
  oldest is now B (at head=1), newest is E (at top=0)

Pop (removes top = 0 -> E, decrements count):
  index:   0   1   2   3
  slots: [ . | B | C | D ]    head = 1, count = 3  (top = (1 + 3 - 1) % 4 = 3 -> D)
```

---

## 4. File & Class Layout

```text
Q14_310625104601/
├── include/
│   ├── Parameter.hpp        # Parameter enum/ID, limits table, state struct
│   ├── Change.hpp           # ActionType, ParamDelta, Change (up to 4 deltas)
│   ├── CircularStack.hpp    # Template bounded stack on circular array (header-only)
│   ├── RevisionLog.hpp      # Separate circular buffer of last 100 audit events
│   ├── Validation.hpp       # Finite double parsing, limit/operator/config checks
│   ├── ConfigManager.hpp    # Owns parameters, undo/redo stacks, revision log
│   ├── CsvHandler.hpp       # Save/restore config CSV & import changes.csv
│   ├── ReportGenerator.hpp  # Export formatted configuration + history report
│   └── Benchmark.hpp        # DoublyLinkedHistory, ShiftingArrayHistory, runner
├── src/
│   ├── Parameter.cpp
│   ├── Change.cpp
│   ├── RevisionLog.cpp
│   ├── Validation.cpp
│   ├── ConfigManager.cpp
│   ├── CsvHandler.cpp
│   ├── ReportGenerator.cpp
│   ├── Benchmark.cpp
│   └── main.cpp             # Interactive CLI menu with safe input handling
├── data/
│   ├── changes.csv          # 250 generated rows (fixed seed) + deliberate invalid rows
│   └── saved_config.csv     # Created at runtime by Save
├── tests/
│   └── test_main.cpp        # Plain assert-based test suite
├── docs/
│   ├── design.md            # Design document and pseudocode
│   ├── benchmark.csv        # Generated in Phase 5
│   └── ...                  # Graphs, test table, report (Phases 5–6)
├── Makefile
└── README.md
```

---

## 5. Pseudocode

### 5.1 `CircularStack<T>` (Bounded Circular Array Stack)

```text
CLASS CircularStack<T>:
    buffer   : array of T of size capacity
    capacity : integer (> 0)
    head     : integer = 0    // index of oldest element
    count    : integer = 0    // current number of elements (0 .. capacity)

    FUNCTION push(value):
        IF count < capacity:
            writeIndex = (head + count) MOD capacity
            buffer[writeIndex] = value
            count = count + 1
        ELSE:   // full: overwrite oldest at head
            buffer[head] = value
            head = (head + 1) MOD capacity

    FUNCTION pop(outValue) -> bool:
        IF count == 0:
            RETURN false
        topIndex = (head + count - 1) MOD capacity
        outValue = buffer[topIndex]
        count = count - 1
        RETURN true

    FUNCTION peek(outValue) -> bool:
        IF count == 0:
            RETURN false
        topIndex = (head + count - 1) MOD capacity
        outValue = buffer[topIndex]
        RETURN true

    FUNCTION clear():
        head = 0
        count = 0

    FUNCTION size() -> integer:     RETURN count
    FUNCTION isEmpty() -> bool:     RETURN count == 0
    FUNCTION isFull() -> bool:      RETURN count == capacity
```

### 5.2 `RevisionLog` (Bounded Circular Log, Capacity 100)

```text
CLASS RevisionLog:
    entries  : array of Change of size capacity (100)
    capacity : integer = 100
    head     : integer = 0    // index of oldest event
    count    : integer = 0    // number of stored events

    FUNCTION record(event):
        IF count < capacity:
            writeIndex = (head + count) MOD capacity
            entries[writeIndex] = event
            count = count + 1
        ELSE:   // full: overwrite oldest event
            entries[head] = event
            head = (head + 1) MOD capacity

    FUNCTION getAllOldestFirst() -> list of Change:
        result = empty list
        FOR i = 0 TO count - 1:
            index = (head + i) MOD capacity
            append entries[index] to result
        RETURN result
```

### 5.3 `Validation`

```text
FUNCTION parseFiniteDouble(text, outValue) -> bool:
    trim whitespace from text
    IF text is empty: RETURN false
    IF text contains 'x' or 'X': RETURN false   // reject hex floats like 0x10
    parse text into double val, tracking end position
    IF parse failed OR end position != end of text:
        RETURN false
    IF val is NaN OR val is Infinity:
        RETURN false
    outValue = val
    RETURN true

FUNCTION validateTimestamp(timestamp) -> Result:
    clean = trim(timestamp)
    IF clean is empty:
        RETURN Error("Timestamp cannot be empty")
    IF length(clean) != 19 OR separators != "---- : :" at positions 4,7,10,13,16:
        RETURN Error("Invalid timestamp format (expected YYYY-MM-DD HH:MM:SS)")
    IF any non-separator character is not an ASCII digit:
        RETURN Error("Non-digit character in timestamp")
    extract year, month, day, hour, minute, second
    IF year < 1 OR month not in 1..12 OR day not in 1..daysInMonth(year, month):
        RETURN Error("Invalid calendar date")
    IF hour not in 0..23 OR minute not in 0..59 OR second not in 0..59:
        RETURN Error("Invalid time of day")
    RETURN Ok

FUNCTION validateChange(paramId, newValue, currentValue, operatorName) -> Result:
    IF paramId is unknown:
        RETURN Error("Unknown parameter ID")
    IF trim(operatorName) is empty:
        RETURN Error("Operator name cannot be empty")
    IF newValue is NaN OR newValue is Infinity:
        RETURN Error("Value must be finite")
    limits = lookupLimits(paramId)
    IF newValue < limits.min OR newValue > limits.max:
        RETURN Error("Value outside allowed range")
    IF abs(newValue - currentValue) <= 1e-9:
        RETURN Error("New value equals current value")
    RETURN Ok
```

### 5.4 `ConfigManager` (Set, Undo, Redo, Atomic Restore)

```text
FUNCTION setParameter(paramId, newValue, operatorName, timestamp) -> Result:
    current = currentValues[paramId]
    check = validateChange(paramId, newValue, current, operatorName)
    IF check failed:
        RETURN check   // redo stack and state remain untouched

    change = Change(timestamp, operatorName, SET, [(paramId, current, newValue)])
    currentValues[paramId] = newValue
    undoStack.push(change)
    redoStack.clear()          // cleared ONLY after a successful change
    revisionLog.record(change)
    RETURN Ok

FUNCTION undo(operatorName, timestamp) -> Result:
    IF undoStack.isEmpty():
        RETURN Error("Nothing to undo")

    undoStack.pop(change)
    FOR each delta in change.deltas (0 .. change.entryCount - 1):
        currentValues[delta.paramId] = delta.oldValue
    redoStack.push(change)

    audit = Change(timestamp, operatorName, UNDO, change.deltas)
    revisionLog.record(audit)  // bounded circular log; undo never deletes past events
    RETURN Ok

FUNCTION redo(operatorName, timestamp) -> Result:
    IF redoStack.isEmpty():
        RETURN Error("Nothing to redo")

    redoStack.pop(change)
    FOR each delta in change.deltas (0 .. change.entryCount - 1):
        currentValues[delta.paramId] = delta.newValue
    undoStack.push(change)

    audit = Change(timestamp, operatorName, REDO, change.deltas)
    revisionLog.record(audit)
    RETURN Ok

FUNCTION restoreConfig(newValues[4], operatorName, timestamp) -> Result:
    // Validate ALL four parameters before modifying anything
    IF trim(operatorName) is empty:
        RETURN Error("Operator name cannot be empty")
    deltas = empty list
    FOR each param in [SPD, TRQ, PRS, TMP]:
        IF newValues[param] is not finite OR outside limits:
            RETURN Error("Invalid saved value; nothing applied")
        IF abs(newValues[param] - currentValues[param]) > 1e-9:
            append (param, currentValues[param], newValues[param]) to deltas

    IF deltas is empty:
        RETURN Error("Saved configuration matches current configuration")

    // Apply atomically as ONE Change
    FOR each delta in deltas:
        currentValues[delta.paramId] = delta.newValue
    change = Change(timestamp, operatorName, RESTORE, deltas)
    undoStack.push(change)
    redoStack.clear()
    revisionLog.record(change)
    RETURN Ok
```

### 5.5 `CsvHandler` (Import Changes CSV)

```text
FUNCTION importChanges(filePath, configManager) -> ImportSummary:
    open filePath
    IF open failed:
        RETURN Error("Cannot open CSV file")

    read and validate header line
    rowNumber = 1
    FOR each non-empty line in file:
        rowNumber = rowNumber + 1
        split line into 5 fields: paramId, oldText, newText, timestamp, operator
        IF field count != 5:
            record error(rowNumber, "Expected 5 columns"); CONTINUE
        IF paramId is unknown:
            record error(rowNumber, "Unknown parameter ID"); CONTINUE
        IF NOT parseFiniteDouble(oldText, oldVal) OR NOT parseFiniteDouble(newText, newVal):
            record error(rowNumber, "Non-numeric/non-finite value"); CONTINUE
        IF NOT validateTimestamp(timestamp):
            record error(rowNumber, "Invalid or empty timestamp"); CONTINUE
        IF abs(oldVal - configManager.getValue(paramId)) > 1e-9:
            record error(rowNumber, "old_value does not match current value"); CONTINUE
        res = configManager.setParameter(paramId, newVal, operator, timestamp)
        IF res failed:
            record error(rowNumber, res.message); CONTINUE
        increment appliedCount

    RETURN ImportSummary(appliedCount, rejectedRows)
```

---

## 6. Test Plan Overview

The following test categories are automated in `tests/test_main.cpp` (using plain `assert`, no framework):

1. **Empty History:** Undo and redo on empty stacks fail safely without changing state.
2. **Basic Round-Trip:** Change → Undo → Redo restores exact values.
3. **Redo Invalidation:** New valid change after undo clears redo.
4. **Rejected Change Safety:** Invalid change (out of range, unknown ID, hex floats like `0x10`, NaN/Inf, empty operator, no-op) leaves values and redo stack untouched.
5. **Boundaries:** Exact `min`, exact `max`, just below `min`, just above `max` for all four parameters.
6. **Capacity & Eviction:** Push 100 changes, then 101st — verify only 100 undos remain and the oldest change is gone.
7. **Multiple Wrap-Arounds:** Push well beyond capacity (e.g., 350+) while verifying FIFO eviction order and LIFO undo order.
8. **Atomic Restore:** Restore a saved configuration changing multiple parameters, then execute a single undo and verify all parameters revert; verify full `double` round-trip precision (`1234.567891`, `5.00001`).
9. **Corrupt & Missing Files:** Restore rejects missing, malformed, incomplete, or out-of-range `saved_config.csv` without altering state or redo.
10. **CSV Import & Timestamp Validation:** Verify valid rows apply, empty/malformed/impossible `YYYY-MM-DD HH:MM:SS` timestamps and mismatched `old_value` / bad rows are rejected with row numbers, and import continues.
11. **Stress Test:** 100,000-change workload under `-fsanitize=address,undefined` with zero leaks and zero undefined behavior.
