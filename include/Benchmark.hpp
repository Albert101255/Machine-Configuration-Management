#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include <cstddef>
#include <string>
#include <vector>

struct BenchmarkResult {
    std::string structureName;
    std::size_t capacity = 0;
    double medianPushMs = 0.0;
    double medianCycleMs = 0.0;
    std::size_t calculatedMemoryBytes = 0;
};

class Benchmark {
public:
    static constexpr std::size_t kPushWorkload = 20000;
    static constexpr std::size_t kRunsPerCase = 5;

    static std::vector<BenchmarkResult> runAll();
    static bool writeCsv(const std::vector<BenchmarkResult>& results,
                         const std::string& filePath = "docs/benchmark.csv");
    static std::string formatTable(const std::vector<BenchmarkResult>& results);
};

#endif // BENCHMARK_HPP
