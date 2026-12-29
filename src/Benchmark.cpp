#include "Benchmark.hpp"

#include "Change.hpp"
#include "CircularStack.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {

volatile double gBenchmarkSink = 0.0;

Change makeSampleChange(std::size_t i) {
    Change c("2026-12-29 09:00:00", "bench", ActionType::SET);
    const double oldV = static_cast<double>(i % 2000);
    const double newV = static_cast<double>((i + 1) % 2000);
    c.addDelta(ParameterId::SPD, oldV, newV);
    return c;
}

double computeMedian(std::vector<double>& samples) {
    std::sort(samples.begin(), samples.end());
    const std::size_t n = samples.size();
    if (n == 0) {
        return 0.0;
    }
    if (n % 2 == 1) {
        return samples[n / 2];
    }
    return 0.5 * (samples[n / 2 - 1] + samples[n / 2]);
}

template <typename HistoryType>
BenchmarkResult benchmarkStructure(const std::string& name,
                                   std::size_t capacity,
                                   std::size_t calcMemBytes) {
    std::vector<double> pushTimes;
    std::vector<double> cycleTimes;
    pushTimes.reserve(Benchmark::kRunsPerCase);
    cycleTimes.reserve(Benchmark::kRunsPerCase);

    // Pre-build Change objects before starting the timer so the benchmark
    // measures only the history structure operations, not test-data creation.
    std::vector<Change> samples;
    samples.reserve(Benchmark::kPushWorkload);
    for (std::size_t i = 0; i < Benchmark::kPushWorkload; ++i) {
        samples.push_back(makeSampleChange(i));
    }

    std::vector<Change> redoBuffer;
    redoBuffer.reserve(Benchmark::kCycleDepth);

    for (std::size_t run = 0; run < Benchmark::kRunsPerCase; ++run) {
        HistoryType history(capacity);
        double localSink = 0.0;

        const auto tPushStart = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < Benchmark::kPushWorkload; ++i) {
            history.push(samples[i]);
        }
        const auto tPushEnd = std::chrono::steady_clock::now();

        Change peeked;
        if (history.peek(peeked) && peeked.entryCount() > 0) {
            localSink += peeked.deltas()[0].newValue;
        }

        const auto tCycleStart = std::chrono::steady_clock::now();
        for (std::size_t cyc = 0; cyc < Benchmark::kUndoRedoCycles; ++cyc) {
            redoBuffer.clear();
            Change popped;
            for (std::size_t k = 0; k < Benchmark::kCycleDepth; ++k) {
                if (history.pop(popped)) {
                    if (popped.entryCount() > 0) {
                        localSink += popped.deltas()[0].oldValue;
                    }
                    redoBuffer.push_back(popped);
                }
            }
            for (auto it = redoBuffer.rbegin(); it != redoBuffer.rend(); ++it) {
                history.push(*it);
            }
        }
        const auto tCycleEnd = std::chrono::steady_clock::now();

        gBenchmarkSink += localSink;

        const double pushMs =
            std::chrono::duration<double, std::milli>(tPushEnd - tPushStart).count();
        const double cycleMs =
            std::chrono::duration<double, std::milli>(tCycleEnd - tCycleStart).count();
        pushTimes.push_back(pushMs);
        cycleTimes.push_back(cycleMs);
    }

    BenchmarkResult res;
    res.structureName = name;
    res.capacity = capacity;
    res.medianPushMs = computeMedian(pushTimes);
    res.medianCycleMs = computeMedian(cycleTimes);
    res.calculatedMemoryBytes = calcMemBytes;
    return res;
}

} // namespace

std::vector<BenchmarkResult> Benchmark::runAll() {
    const std::array<std::size_t, 3> capacities = {100, 1000, 5000};
    std::vector<BenchmarkResult> results;
    results.reserve(capacities.size() * 3);

    for (std::size_t cap : capacities) {
        const std::size_t circMem = sizeof(CircularStack<Change>) + cap * sizeof(Change);
        const std::size_t dllMem = DoublyLinkedHistory<Change>::calculatedMemoryBytes(cap);
        const std::size_t shiftMem = ShiftingArrayHistory<Change>::calculatedMemoryBytes(cap);

        results.push_back(benchmarkStructure<CircularStack<Change>>("CircularArray", cap, circMem));
        results.push_back(benchmarkStructure<DoublyLinkedHistory<Change>>("DoublyLinkedList", cap, dllMem));
        results.push_back(benchmarkStructure<ShiftingArrayHistory<Change>>("ShiftingArray", cap, shiftMem));
    }

    return results;
}

bool Benchmark::writeCsv(const std::vector<BenchmarkResult>& results,
                         const std::string& filePath) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }

    out << "structure,capacity,median_push_ms,median_cycle_ms,calculated_memory_bytes\n";
    out << std::fixed << std::setprecision(4);
    for (const auto& r : results) {
        out << r.structureName << ","
            << r.capacity << ","
            << r.medianPushMs << ","
            << r.medianCycleMs << ","
            << r.calculatedMemoryBytes << "\n";
    }
    return out.good();
}

std::string Benchmark::formatTable(const std::vector<BenchmarkResult>& results) {
    std::ostringstream oss;
    oss << "\n=== History Structure Benchmark (20,000 pushes; "
        << kUndoRedoCycles << " undo/redo cycles x " << kCycleDepth
        << "; median of " << kRunsPerCase << " runs) ===\n";
    oss << "Note: Memory is CALCULATED from sizeof(element/node/pointers), not heap-measured,\n"
        << "      and EXCLUDES heap-allocated std::string character buffers inside Change.\n";
    oss << "      sizeof(Change) = " << sizeof(Change)
        << " bytes, sizeof(DoublyLinkedHistory<Change>::Node) = "
        << sizeof(DoublyLinkedHistory<Change>::Node) << " bytes.\n\n";

    oss << std::left << std::setw(18) << "Structure"
        << std::right << std::setw(10) << "Capacity"
        << std::setw(16) << "Push (ms)"
        << std::setw(16) << "Cycle (ms)"
        << std::setw(22) << "Calc Memory (bytes)\n";
    oss << std::string(82, '-') << "\n";

    oss << std::fixed << std::setprecision(3);
    for (const auto& r : results) {
        oss << std::left << std::setw(18) << r.structureName
            << std::right << std::setw(10) << r.capacity
            << std::setw(16) << r.medianPushMs
            << std::setw(16) << r.medianCycleMs
            << std::setw(21) << r.calculatedMemoryBytes << "\n";
    }
    return oss.str();
}
