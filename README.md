# Q14 Machine Configuration Management (C++17)

- **Student:** Abraham Albert R
- **Register No.:** 310625104601
- **Course:** Data Structures Using C++
- **Standard:** C++17 (no external libraries)

## Overview

A console-based industrial machine configuration manager that tracks four parameters with inclusive limits:

| ID | Parameter | Unit | Min | Max | Default |
| --- | --- | --- | ---: | ---: | ---: |
| `SPD` | Speed | rpm | 0 | 3000 | 1500 |
| `TRQ` | Torque | Nm | 0 | 500 | 200 |
| `PRS` | Pressure | bar | 0 | 10 | 5 |
| `TMP` | Temperature | deg C | 20 | 250 | 80 |

Key features:
- Custom bounded `CircularStack<Change>` (capacity 100) for undo and redo — **O(1)** push/pop/evict, no `std::stack`, `std::deque`, `std::list`, or `std::queue`.
- Separate bounded circular log (`RevisionLog`, capacity 100) recording `SET`, `UNDO`, `REDO`, and `RESTORE` events (undo never deletes from it; oldest entries are overwritten when full).
- Full input validation (unknown ID, non-numeric, NaN/Inf, out-of-range, empty operator, no-op).
- Redo cleared only on a successful new change; rejected changes never alter state or redo.
- Save to `data/saved_config.csv` and atomic restore (all-or-nothing, single undo reverses the whole restore).
- CSV import (`data/changes.csv`, 250 seeded rows including 7 deliberate invalid rows) with row-number rejection reporting.
- Built-in benchmark comparing `CircularArray`, `DoublyLinkedList`, and `ShiftingArray` at capacities 100, 1,000, and 5,000.

## Build & Run

Compile with `-std=c++17 -O2 -Wall -Wextra -Wpedantic`:

```bash
# Build app and run unit tests
make all

# Run the interactive application
./q14_app

# Run tests with AddressSanitizer + UndefinedBehaviorSanitizer
make test-san

# Clean build artifacts
make clean
```

> **Note:** On systems with `/etc/ld.so.preload` entries, the `Makefile` automatically passes `LD_PRELOAD=$(g++ -print-file-name=libasan.so)` when running `make test-san`.

## Interactive Menu

1. Display configuration
2. Change a setpoint
3. Undo
4. Redo
5. Show revision history
6. Save configuration (`data/saved_config.csv`)
7. Restore configuration (atomic single-change restore)
8. Import CSV (`data/changes.csv`)
9. Export report (`docs/exported_report.txt`)
10. Run benchmark (writes `docs/benchmark.csv`)
11. Exit

## Project Structure

```text
Q14_310625104601/
├── include/      # Class headers (Parameter, Change, CircularStack, RevisionLog, Validation, ConfigManager, CsvHandler, ReportGenerator, Benchmark)
├── src/          # Corresponding .cpp implementations and main.cpp
├── data/         # changes.csv (250 seeded rows) and saved_config.csv
├── tests/        # test_main.cpp (plain assert-based test suite)
├── scripts/      # plot_benchmark.py (generates docs/benchmark_graph.png from docs/benchmark.csv)
├── docs/         # design.md, test_table.md, benchmark_and_complexity.md, benchmark.csv, benchmark_graph.png, report.md
├── Makefile
└── README.md
```

## Documentation

- [Design Document & Pseudocode](docs/design.md)
- [Test Table](docs/test_table.md)
- [Complexity & Benchmark Results](docs/benchmark_and_complexity.md)
- [Technical Report](docs/report.md)
