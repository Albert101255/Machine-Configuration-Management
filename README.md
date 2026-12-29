# Machine Configuration Management (C++17)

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
- Full input validation: unknown ID, non-numeric text, hexadecimal floats (e.g. `0x10`), `NaN`/`Inf`, out-of-range values, empty operator, no-op, and strict `YYYY-MM-DD HH:MM:SS` calendar timestamps on CSV import.
- Redo cleared only on a successful new change; rejected changes never alter state or redo.
- Save to `data/saved_config.csv` with full `double` round-trip precision (`std::numeric_limits<double>::max_digits10`) and atomic restore (all-or-nothing, single undo reverses the whole restore).
- CSV import (`data/changes.csv`, 250 seeded rows: 243 applied, 7 deliberate invalid rows rejected with row numbers, 143 evicted past the 100-item cap).
- Built-in benchmark comparing `CircularArray`, `DoublyLinkedList`, and `ShiftingArray` at capacities 100, 1,000, and 5,000 (pre-built `Change` objects, 5 runs each, median reported, calculated memory excluding `std::string` heap buffers).
- **17 / 17** plain-`assert` tests pass with zero warnings under `-O2` and zero leaks/UB under `-fsanitize=address,undefined`.

## Build & Run

Compile with `-std=c++17 -O2 -Wall -Wextra -Wpedantic`:

```bash
# Build app and run unit tests
make all

# Run the interactive application
./machine_config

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
Machine-Configuration-Management/
├── include/      # Class headers (Parameter, Change, CircularStack, RevisionLog, Validation, ConfigManager, CsvHandler, ReportGenerator, Benchmark)
├── src/          # Corresponding .cpp implementations and main.cpp
├── data/         # changes.csv (250 seeded rows) and saved_config.csv
├── tests/        # test_main.cpp (plain assert-based test suite)
├── scripts/      # plot_benchmark.py (generates docs/benchmark_graph.png from docs/benchmark.csv)
├── docs/         # design.md, test_table.md, benchmark_and_complexity.md, benchmark.csv, benchmark_graph.png, report.md
├── Makefile
└── README.md
```

## Benchmark Snapshot (20,000 Pre-Built Pushes, Median of 5 Runs)

From `docs/benchmark.csv` (`sizeof(Change) = 176 B`, `sizeof(Node) = 192 B`; memory is **calculated**, excluding `std::string` heap buffers):

| Structure | Cap 100 Push (ms) | Cap 1,000 Push (ms) | Cap 5,000 Push (ms) | Cap 5,000 Calc Mem |
| --- | ---: | ---: | ---: | ---: |
| `CircularArray` (chosen) | 0.546 | 0.571 | 0.670 | 880,056 B |
| `DoublyLinkedList` | 1.055 | 0.853 | 0.929 | 960,032 B |
| `ShiftingArray` | 35.801 | 342.034 | 1,330.177 | 880,040 B |

## Documentation

- [Design Document & Pseudocode](docs/design.md)
- [Test Table](docs/test_table.md)
- [Complexity & Benchmark Results](docs/benchmark_and_complexity.md)
- [Technical Report](docs/report.md)
- [GitHub Repository](https://github.com/Albert101255/Machine-Configuration-Management)
