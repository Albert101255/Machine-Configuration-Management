#include "Benchmark.hpp"
#include "ConfigManager.hpp"
#include "CsvHandler.hpp"
#include "ReportGenerator.hpp"
#include "Validation.hpp"

#include <iostream>
#include <string>

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return line;
}

bool readMenuChoice(int& outChoice) {
    const std::string raw = readLine("\nEnter choice (1-11): ");
    if (std::cin.eof() && raw.empty()) {
        return false;
    }
    const std::string trimmed = Validation::trim(raw);
    if (trimmed.empty()) {
        outChoice = -1;
        return true;
    }
    std::size_t idx = 0;
    try {
        const int val = std::stoi(trimmed, &idx);
        if (idx != trimmed.size()) {
            outChoice = -1;
        } else {
            outChoice = val;
        }
    } catch (...) {
        outChoice = -1;
    }
    return true;
}

void printMenu() {
    std::cout << "\n========================================\n"
              << "  Q14 Machine Configuration Management\n"
              << "========================================\n"
              << " 1. Display configuration\n"
              << " 2. Change a setpoint\n"
              << " 3. Undo\n"
              << " 4. Redo\n"
              << " 5. Show revision history\n"
              << " 6. Save configuration\n"
              << " 7. Restore configuration\n"
              << " 8. Import CSV (changes.csv)\n"
              << " 9. Export report\n"
              << "10. Run benchmark\n"
              << "11. Exit\n";
}

void handleChangeSetpoint(ConfigManager& manager) {
    const std::string code = readLine("Parameter ID (SPD, TRQ, PRS, TMP): ");
    const std::string valText = readLine("New value: ");
    double newVal = 0.0;
    if (!Validation::parseFiniteDouble(valText, newVal)) {
        std::cout << "[REJECTED] Invalid numeric value (NaN/Inf/text rejected).\n";
        return;
    }
    const std::string op = readLine("Operator name: ");
    const OpResult res = manager.setParameterByCode(code, newVal, op, "");
    std::cout << (res.ok ? "[OK] " : "[REJECTED] ") << res.message << "\n";
}

void handleUndo(ConfigManager& manager) {
    const std::string op = readLine("Operator name: ");
    const OpResult res = manager.undo(op, "");
    std::cout << (res.ok ? "[OK] " : "[REJECTED] ") << res.message << "\n";
}

void handleRedo(ConfigManager& manager) {
    const std::string op = readLine("Operator name: ");
    const OpResult res = manager.redo(op, "");
    std::cout << (res.ok ? "[OK] " : "[REJECTED] ") << res.message << "\n";
}

void handleSave(const ConfigManager& manager) {
    const OpResult res = CsvHandler::saveConfig(manager);
    std::cout << (res.ok ? "[OK] " : "[ERROR] ") << res.message << "\n";
}

void handleRestore(ConfigManager& manager) {
    const std::string op = readLine("Operator name: ");
    const OpResult res = CsvHandler::restoreConfigFromFile(manager, op);
    std::cout << (res.ok ? "[OK] " : "[REJECTED] ") << res.message << "\n";
}

void handleImportCsv(ConfigManager& manager) {
    const std::string path = Validation::trim(
        readLine("CSV path [Enter for data/changes.csv]: "));
    const std::string target = path.empty() ? CsvHandler::kDefaultChangesCsvPath : path;

    const ImportSummary summary = CsvHandler::importChanges(manager, target);
    if (!summary.errorMessage.empty()) {
        std::cout << "[ERROR] " << summary.errorMessage << "\n";
        return;
    }
    std::cout << "[OK] Processed " << summary.totalRows << " rows: "
              << summary.appliedRows << " applied, "
              << summary.rejected.size() << " rejected.\n";
    for (const auto& rej : summary.rejected) {
        std::cout << "  - Row " << rej.rowNumber << ": " << rej.reason << "\n";
    }
}

void handleExportReport(const ConfigManager& manager) {
    const OpResult res = ReportGenerator::exportReport(manager);
    std::cout << (res.ok ? "[OK] " : "[ERROR] ") << res.message << "\n";
}

void handleBenchmark() {
    std::cout << "Running benchmark (20,000 pushes + undo/redo cycles, 5 runs each)...\n";
    const auto results = Benchmark::runAll();
    std::cout << Benchmark::formatTable(results);
    if (!results.empty()) {
        if (Benchmark::writeCsv(results)) {
            std::cout << "[OK] Wrote docs/benchmark.csv\n";
        } else {
            std::cout << "[ERROR] Could not write docs/benchmark.csv\n";
        }
    }
}

} // namespace

int main() {
    ConfigManager manager;
    std::cout << "Machine Configuration Manager (Q14) - Abraham Albert R (310625104601)\n";

    bool running = true;
    while (running) {
        printMenu();
        int choice = -1;
        if (!readMenuChoice(choice)) {
            std::cout << "\nInput stream closed. Exiting.\n";
            break;
        }

        switch (choice) {
            case 1:
                std::cout << "\n" << ReportGenerator::formatConfiguration(manager);
                break;
            case 2:
                handleChangeSetpoint(manager);
                break;
            case 3:
                handleUndo(manager);
                break;
            case 4:
                handleRedo(manager);
                break;
            case 5:
                std::cout << "\n" << ReportGenerator::formatRevisionHistory(manager);
                break;
            case 6:
                handleSave(manager);
                break;
            case 7:
                handleRestore(manager);
                break;
            case 8:
                handleImportCsv(manager);
                break;
            case 9:
                handleExportReport(manager);
                break;
            case 10:
                handleBenchmark();
                break;
            case 11:
                std::cout << "Exiting.\n";
                running = false;
                break;
            default:
                std::cout << "[ERROR] Invalid choice. Please enter a number from 1 to 11.\n";
                break;
        }
    }
    return 0;
}
