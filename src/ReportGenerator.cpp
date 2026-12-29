#include "ReportGenerator.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>

std::string ReportGenerator::formatConfiguration(const ConfigManager& manager) {
    std::ostringstream oss;
    oss << "=== Current Machine Configuration ===\n";
    oss << std::left << std::setw(6) << "ID"
        << std::setw(14) << "Parameter"
        << std::right << std::setw(12) << "Value"
        << "  " << std::left << std::setw(8) << "Unit"
        << "Allowed Range\n";
    oss << std::string(58, '-') << "\n";

    for (const auto& s : ParameterTable::all()) {
        oss << std::left << std::setw(6) << s.code
            << std::setw(14) << s.name
            << std::right << std::fixed << std::setprecision(2)
            << std::setw(12) << manager.getValue(s.id)
            << "  " << std::left << std::setw(8) << s.unit
            << "[" << std::setprecision(0) << s.minVal << ", " << s.maxVal << "]\n";
    }
    oss << "Undo available: " << manager.undoCount()
        << " | Redo available: " << manager.redoCount()
        << " | Evicted (undo): " << manager.undoEvictedCount() << "\n";
    return oss.str();
}

std::string ReportGenerator::formatRevisionHistory(const ConfigManager& manager) {
    std::ostringstream oss;
    const auto entries = manager.revisionHistory();
    oss << "=== Revision History (last " << manager.revisionLog().capacity()
        << " events, oldest first; showing " << entries.size()
        << ", evicted " << manager.revisionLog().evictedCount() << ") ===\n";

    if (entries.empty()) {
        oss << "(no events recorded yet)\n";
        return oss.str();
    }

    oss << std::left << std::setw(5) << "#"
        << std::setw(21) << "Timestamp"
        << std::setw(10) << "Action"
        << std::setw(14) << "Operator"
        << "Details\n";
    oss << std::string(80, '-') << "\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        oss << std::left << std::setw(5) << (i + 1)
            << std::setw(21) << e.timestamp()
            << std::setw(10) << Change::actionTypeToString(e.actionType())
            << std::setw(14) << e.operatorName()
            << e.summarize() << "\n";
    }
    return oss.str();
}

std::string ReportGenerator::buildFullReport(const ConfigManager& manager) {
    std::ostringstream oss;
    oss << "Q14 Machine Configuration Management - Report\n";
    oss << "Student: Abraham Albert R (Register No. 310625104601)\n";
    oss << "Generated: " << ConfigManager::currentTimestamp() << "\n\n";
    oss << formatConfiguration(manager) << "\n";
    oss << formatRevisionHistory(manager);
    return oss.str();
}

OpResult ReportGenerator::exportReport(const ConfigManager& manager,
                                       const std::string& filePath) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return OpResult::failure("Cannot open report file for writing: " + filePath);
    }
    out << buildFullReport(manager);
    if (!out.good()) {
        return OpResult::failure("Failed while writing report to: " + filePath);
    }
    return OpResult::success("Exported report to " + filePath);
}
