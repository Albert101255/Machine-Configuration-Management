# Test Results Table — Q14 Machine Configuration Management

- **Test Suite:** `tests/test_main.cpp` (plain `assert`-based, no external framework)
- **Compiler Flags:** `-std=c++17 -O2 -Wall -Wextra -Wpedantic` (zero warnings)
- **Sanitizer Run:** `-fsanitize=address,undefined -fno-omit-frame-pointer` (zero leaks, zero UB)
- **Total Tests:** 17 / 17 Passed

| # | Test Function | Category | Input / Scenario | Expected | Actual | Result |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `testCircularStackEmpty` | Empty | Fresh `CircularStack<int>(5)`; call `peek` and `pop` | `isEmpty()==true`, `size()==0`, `peek/pop` return `false` | Returned `false`, `size()==0`, `out` unchanged | PASS |
| 2 | `testCircularStackPushPopLifo` | Normal | Push `10, 20, 30`; `peek`, then `pop` all | `peek==30` (size 3); pops `30, 20, 10`, then empty | Popped `30, 20, 10`, then empty | PASS |
| 3 | `testCircularStackWrapAround` | Wrap-around | Capacity 4; push `1..15`, pop 2, push `16, 17`, pop all | Evicted 11; pops `15, 14`, then `17, 16, 13, 12` | Exact order matched, empty after 4 pops | PASS |
| 4 | `testUndoRedoEmptyHistory` | Empty | Fresh `ConfigManager`; call `undo` and `redo` | Both rejected, values stay default, log empty | Rejected, `SPD==1500.0`, log empty | PASS |
| 5 | `testChangeUndoRedoExact` | Normal | Set `SPD=1800`, `undo`, `redo` | `1800 -> 1500 -> 1800`; log has `SET, UNDO, REDO` | Exact values restored; log size 3 (`SET, UNDO, REDO`) | PASS |
| 6 | `testNewChangeClearsRedo` | Redo rule | Set `TRQ=250`, `300`, `undo`, set `220`, `redo` | Redo cleared (`redoCount==0`), `redo` rejected | `redoCount==0`, `redo` rejected, `TRQ==220.0` | PASS |
| 7 | `testRejectedChangeKeepsRedo` | Invalid | Create redo item; try unknown ID, `10.1`, `-0.1`, `NaN`, `Inf`, blank operator, no-op `5.0`, hex floats (`0x10`, `0X1.8p3`, `-0x1p2`), and bad `parseFiniteDouble` inputs | All rejected; `PRS==5.0`, `redoCount==1`, `redo` restores `7.5` | All rejected, redo preserved, `redo` restored `7.5` | PASS |
| 8 | `testBoundariesAllParameters` | Boundary | For `SPD, TRQ, PRS, TMP`: set exact `min`, exact `max`, `min-0.001`, `max+0.001` | Exact limits succeed; just outside rejected | All exact limits accepted; all outside rejected | PASS |
| 9 | `testEviction100And101` | Capacity | Push 100 `SPD` changes (`1001..1100`), then 101st (`1101`), undo until empty | `evicted==1`; exactly 100 undos; stops at `1001.0` | 100 undos performed, stopped at `1001.0` | PASS |
| 10 | `testMultipleWrapAroundsConfig` | Wrap-around | Push 350 `SPD` changes (`501..850`), undo until empty | `evicted==250`, log size 100, stops at `750.0` | 100 undos performed, stopped at `750.0` | PASS |
| 11 | `testAtomicRestoreOneUndo` | Restore | Invalid restore (`TRQ=600`), then valid restore of all 4 params, then 1 `undo` | Invalid restore keeps redo & state; 1 undo reverts all 4 | Both verified; single undo reverted all 4 params | PASS |
| 12 | `testStress100kConfig` | Stress | Apply 100,000 `SPD` changes, then undo until empty | `undoCount==100`, `evicted==99900`, 100 undos, zero leaks | Passed under both `-O2` and ASan/UBSan | PASS |
| 13 | `testSaveRestoreAndOneUndo` | File I/O | Save 4 params, change `SPD`/`TRQ`, restore, 1 `undo`; then save `SPD=1234.567891` and `PRS=5.00001`, try immediate restore, change `SPD=1000.0`, restore | Restore applies all 4 and 1 undo reverts `SPD`/`TRQ`; immediate restore rejected as no-op; final restore returns exact `1234.567891` and `5.00001` | Exact values restored, reverted, and round-tripped without truncation | PASS |
| 14 | `testCorruptAndMissingSavedFile` | File error | Restore from missing file, out-of-range CSV, incomplete CSV | All rejected, state unchanged, `redoCount==1` preserved | All rejected, state & redo preserved | PASS |
| 15 | `testImportChangesCsv` | CSV import | Import `data/changes.csv` (250 rows, 7 deliberate invalid rows) | 250 processed, 243 applied, 7 rejected, 143 evicted | `250 total, 243 applied, 7 rejected, 143 evicted` | PASS |
| 16 | `testBenchmarkAlternativeStructures` | Benchmark | Push `1..7` into `DoublyLinkedHistory(3)` and `ShiftingArrayHistory(3)` | Both pop `7, 6, 5` then report empty | Both popped `7, 6, 5` and became empty | PASS |
| 17 | `testTimestampValidationAndCsvImport` | Timestamp / CSV | Validate good/leap-year timestamps, reject empty/whitespace/wrong-format/invalid-date/time, then import 4-row CSV (rows 2–4 bad timestamps, row 5 valid) | Rows 2, 3, 4 rejected with exact row numbers; row 5 applied (`SPD==1800.0`) | 4 total, 1 applied, 3 rejected (rows 2, 3, 4), `SPD==1800.0` | PASS |

## CLI Smoke Test

Tested invalid menu input (`invalid`, `99`), display (`1`), CSV import (`8` with default `data/changes.csv`), revision history (`5`), save (`6`), export report (`9`), and exit (`11`). The menu recovered cleanly from invalid input without crashing and produced `data/saved_config.csv` and `docs/exported_report.txt`.
