#include "CircularStack.hpp"
#include "ConfigManager.hpp"
#include "Validation.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

namespace {

// --- Phase 2: CircularStack tests ---

void testCircularStackEmpty() {
    CircularStack<int> s(5);
    assert(s.isEmpty());
    assert(!s.isFull());
    assert(s.size() == 0);
    assert(s.capacity() == 5);
    assert(s.evictedCount() == 0);

    int out = -1;
    assert(!s.peek(out));
    assert(!s.pop(out));
    assert(out == -1);
    std::cout << "[PASS] testCircularStackEmpty\n";
}

void testCircularStackPushPopLifo() {
    CircularStack<int> s(5);
    s.push(10);
    s.push(20);
    s.push(30);
    assert(s.size() == 3);

    int out = 0;
    assert(s.peek(out) && out == 30);
    assert(s.pop(out) && out == 30);
    assert(s.pop(out) && out == 20);
    assert(s.pop(out) && out == 10);
    assert(s.isEmpty());
    std::cout << "[PASS] testCircularStackPushPopLifo\n";
}

void testCircularStackWrapAround() {
    CircularStack<int> s(4);
    for (int i = 1; i <= 15; ++i) {
        s.push(i);
    }
    assert(s.isFull());
    assert(s.size() == 4);
    assert(s.evictedCount() == 11);

    int out = 0;
    assert(s.pop(out) && out == 15);
    assert(s.pop(out) && out == 14);
    s.push(16);
    s.push(17);
    assert(s.pop(out) && out == 17);
    assert(s.pop(out) && out == 16);
    assert(s.pop(out) && out == 13);
    assert(s.pop(out) && out == 12);
    assert(s.isEmpty());
    std::cout << "[PASS] testCircularStackWrapAround\n";
}

// --- Phase 3: ConfigManager, Validation, RevisionLog tests ---

void testUndoRedoEmptyHistory() {
    ConfigManager cm;
    assert(!cm.undo("op1", "2026-12-29 09:00:00").ok);
    assert(!cm.redo("op1", "2026-12-29 09:00:00").ok);
    assert(cm.getValue(ParameterId::SPD) == 1500.0);
    assert(cm.revisionHistory().empty());
    std::cout << "[PASS] testUndoRedoEmptyHistory\n";
}

void testChangeUndoRedoExact() {
    ConfigManager cm;
    assert(cm.setParameter(ParameterId::SPD, 1800.0, "alice", "t1").ok);
    assert(cm.getValue(ParameterId::SPD) == 1800.0);
    assert(cm.undoCount() == 1);
    assert(cm.redoCount() == 0);

    assert(cm.undo("alice", "t2").ok);
    assert(cm.getValue(ParameterId::SPD) == 1500.0);
    assert(cm.undoCount() == 0);
    assert(cm.redoCount() == 1);

    assert(cm.redo("alice", "t3").ok);
    assert(cm.getValue(ParameterId::SPD) == 1800.0);
    assert(cm.undoCount() == 1);
    assert(cm.redoCount() == 0);

    // Revision log must keep SET, UNDO, and REDO (undo never deletes from log).
    const auto log = cm.revisionHistory();
    assert(log.size() == 3);
    assert(log[0].actionType() == ActionType::SET);
    assert(log[1].actionType() == ActionType::UNDO);
    assert(log[2].actionType() == ActionType::REDO);
    std::cout << "[PASS] testChangeUndoRedoExact\n";
}

void testNewChangeClearsRedo() {
    ConfigManager cm;
    assert(cm.setParameter(ParameterId::TRQ, 250.0, "bob", "t1").ok);
    assert(cm.setParameter(ParameterId::TRQ, 300.0, "bob", "t2").ok);
    assert(cm.undo("bob", "t3").ok);
    assert(cm.redoCount() == 1);

    assert(cm.setParameter(ParameterId::TRQ, 220.0, "bob", "t4").ok);
    assert(cm.redoCount() == 0);
    assert(!cm.redo("bob", "t5").ok);
    assert(cm.getValue(ParameterId::TRQ) == 220.0);
    std::cout << "[PASS] testNewChangeClearsRedo\n";
}

void testRejectedChangeKeepsRedo() {
    ConfigManager cm;
    assert(cm.setParameter(ParameterId::PRS, 7.5, "carol", "t1").ok);
    assert(cm.undo("carol", "t2").ok);
    assert(cm.redoCount() == 1);

    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    assert(!cm.setParameterByCode("BAD", 1.0, "carol", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, 10.1, "carol", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, -0.1, "carol", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, nanVal, "carol", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, infVal, "carol", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, 6.0, "   ", "t3").ok);
    assert(!cm.setParameter(ParameterId::PRS, 5.0, "carol", "t3").ok); // equal to current

    double parsed = 0.0;
    assert(!Validation::parseFiniteDouble("abc", parsed));
    assert(!Validation::parseFiniteDouble("12.3xyz", parsed));
    assert(!Validation::parseFiniteDouble("NaN", parsed));
    assert(!Validation::parseFiniteDouble("inf", parsed));
    assert(!Validation::parseFiniteDouble("-inf", parsed));
    assert(!Validation::parseFiniteDouble("", parsed));
    assert(Validation::parseFiniteDouble("  42.5  ", parsed) && parsed == 42.5);

    // State and redo must be completely untouched.
    assert(cm.getValue(ParameterId::PRS) == 5.0);
    assert(cm.redoCount() == 1);
    assert(cm.undoCount() == 0);
    assert(cm.redo("carol", "t4").ok);
    assert(cm.getValue(ParameterId::PRS) == 7.5);
    std::cout << "[PASS] testRejectedChangeKeepsRedo\n";
}

void testBoundariesAllParameters() {
    ConfigManager cm;
    for (const auto& s : ParameterTable::all()) {
        assert(cm.setParameter(s.id, s.minVal, "op", "t").ok);
        assert(cm.getValue(s.id) == s.minVal);
        assert(cm.setParameter(s.id, s.maxVal, "op", "t").ok);
        assert(cm.getValue(s.id) == s.maxVal);
        assert(!cm.setParameter(s.id, s.minVal - 0.001, "op", "t").ok);
        assert(!cm.setParameter(s.id, s.maxVal + 0.001, "op", "t").ok);
        assert(cm.getValue(s.id) == s.maxVal);
    }
    std::cout << "[PASS] testBoundariesAllParameters\n";
}

void testEviction100And101() {
    ConfigManager cm;
    for (int i = 1; i <= 100; ++i) {
        assert(cm.setParameter(ParameterId::SPD, 1000.0 + i, "op", "t").ok);
    }
    assert(cm.undoCount() == 100);
    assert(cm.undoEvictedCount() == 0);

    // 101st change evicts change #1 (1500 -> 1001).
    assert(cm.setParameter(ParameterId::SPD, 1101.0, "op", "t").ok);
    assert(cm.undoCount() == 100);
    assert(cm.undoEvictedCount() == 1);

    int undos = 0;
    while (cm.undo("op", "t").ok) {
        ++undos;
    }
    assert(undos == 100);
    // After 100 undos we stop at change #1's new value (1001), NOT default 1500.
    assert(cm.getValue(ParameterId::SPD) == 1001.0);
    std::cout << "[PASS] testEviction100And101\n";
}

void testMultipleWrapAroundsConfig() {
    ConfigManager cm;
    for (int i = 1; i <= 350; ++i) {
        assert(cm.setParameter(ParameterId::SPD, 500.0 + i, "op", "t").ok);
    }
    assert(cm.undoCount() == 100);
    assert(cm.undoEvictedCount() == 250);
    assert(cm.revisionLog().size() == 100);
    assert(cm.revisionLog().evictedCount() == 250);

    int undos = 0;
    while (cm.undo("op", "t").ok) {
        ++undos;
    }
    assert(undos == 100);
    assert(cm.getValue(ParameterId::SPD) == 750.0); // value right after change #250
    std::cout << "[PASS] testMultipleWrapAroundsConfig\n";
}

void testAtomicRestoreOneUndo() {
    ConfigManager cm;
    assert(cm.setParameter(ParameterId::SPD, 2100.0, "op", "t1").ok);
    assert(cm.setParameter(ParameterId::TRQ, 350.0, "op", "t2").ok);

    // Invalid restore must apply nothing and keep redo intact.
    assert(cm.undo("op", "t3").ok);
    assert(cm.redoCount() == 1);
    const std::array<double, PARAM_COUNT> badVals = {1000.0, 600.0, 5.0, 80.0};
    assert(!cm.restoreConfig(badVals, "op", "t4").ok);
    assert(cm.getValue(ParameterId::SPD) == 2100.0);
    assert(cm.getValue(ParameterId::TRQ) == 200.0);
    assert(cm.redoCount() == 1);

    // Valid restore changes all 4 parameters as ONE change.
    const std::array<double, PARAM_COUNT> saved = {1200.0, 150.0, 3.0, 95.0};
    assert(cm.restoreConfig(saved, "op", "t5").ok);
    assert(cm.redoCount() == 0);
    assert(cm.getValue(ParameterId::SPD) == 1200.0);
    assert(cm.getValue(ParameterId::TRQ) == 150.0);
    assert(cm.getValue(ParameterId::PRS) == 3.0);
    assert(cm.getValue(ParameterId::TMP) == 95.0);

    // A single undo must revert ALL four parameters back to pre-restore state.
    assert(cm.undo("op", "t6").ok);
    assert(cm.getValue(ParameterId::SPD) == 2100.0);
    assert(cm.getValue(ParameterId::TRQ) == 200.0);
    assert(cm.getValue(ParameterId::PRS) == 5.0);
    assert(cm.getValue(ParameterId::TMP) == 80.0);
    std::cout << "[PASS] testAtomicRestoreOneUndo\n";
}

void testStress100kConfig() {
    ConfigManager cm;
    for (int i = 0; i < 100000; ++i) {
        const double nextSpd = 100.0 + static_cast<double>(i % 2000);
        assert(cm.setParameter(ParameterId::SPD, nextSpd, "stress", "ts").ok);
    }
    assert(cm.undoCount() == 100);
    assert(cm.undoEvictedCount() == 99900);
    assert(cm.revisionLog().size() == 100);

    int undos = 0;
    while (cm.undo("stress", "ts").ok) {
        ++undos;
    }
    assert(undos == 100);
    std::cout << "[PASS] testStress100kConfig\n";
}

} // namespace

int main() {
    testCircularStackEmpty();
    testCircularStackPushPopLifo();
    testCircularStackWrapAround();

    testUndoRedoEmptyHistory();
    testChangeUndoRedoExact();
    testNewChangeClearsRedo();
    testRejectedChangeKeepsRedo();
    testBoundariesAllParameters();
    testEviction100And101();
    testMultipleWrapAroundsConfig();
    testAtomicRestoreOneUndo();
    testStress100kConfig();

    std::cout << "All Phase 2 + Phase 3 tests passed.\n";
    return 0;
}
