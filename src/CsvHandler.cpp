#include "CsvHandler.hpp"

#include "Validation.hpp"

#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace {

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (char ch : line) {
        if (ch == ',') {
            fields.push_back(Validation::trim(current));
            current.clear();
        } else if (ch != '\r') {
            current.push_back(ch);
        }
    }
    fields.push_back(Validation::trim(current));
    return fields;
}

} // namespace

OpResult CsvHandler::saveConfig(const ConfigManager& manager, const std::string& filePath) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return OpResult::failure("Cannot open file for writing: " + filePath);
    }

    out << "parameter_id,value\n";
    // Write full round-trip precision so restored doubles match saved values exactly.
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (std::size_t i = 0; i < PARAM_COUNT; ++i) {
        const auto& s = ParameterTable::specByIndex(i);
        out << s.code << "," << manager.getValue(s.id) << "\n";
    }

    if (!out.good()) {
        return OpResult::failure("Failed while writing saved configuration to: " + filePath);
    }
    return OpResult::success("Saved configuration to " + filePath);
}

OpResult CsvHandler::loadConfigFile(const std::string& filePath,
                                    std::array<double, PARAM_COUNT>& outValues) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return OpResult::failure("Saved config file not found or cannot be opened: " + filePath);
    }

    std::string line;
    if (!std::getline(in, line)) {
        return OpResult::failure("Saved config file is empty: " + filePath);
    }
    const auto header = splitCsvLine(line);
    if (header.size() != 2 || header[0] != "parameter_id" || header[1] != "value") {
        return OpResult::failure("Invalid saved config header (expected parameter_id,value).");
    }

    std::array<bool, PARAM_COUNT> seen = {false, false, false, false};
    std::size_t rowNum = 1;
    while (std::getline(in, line)) {
        ++rowNum;
        if (Validation::trim(line).empty()) {
            continue;
        }
        const auto fields = splitCsvLine(line);
        if (fields.size() != 2) {
            return OpResult::failure("Corrupt row " + std::to_string(rowNum) + ": expected 2 columns.");
        }
        ParameterId id = ParameterId::SPD;
        if (!ParameterTable::parseId(fields[0], id)) {
            return OpResult::failure("Row " + std::to_string(rowNum) + ": unknown parameter ID '" + fields[0] + "'.");
        }
        const std::size_t idx = ParameterTable::toIndex(id);
        if (seen[idx]) {
            return OpResult::failure("Row " + std::to_string(rowNum) + ": duplicate parameter '" + fields[0] + "'.");
        }
        double val = 0.0;
        if (!Validation::parseFiniteDouble(fields[1], val)) {
            return OpResult::failure("Row " + std::to_string(rowNum) + ": invalid numeric value '" + fields[1] + "'.");
        }
        OpResult rangeRes = Validation::validateRange(id, val);
        if (!rangeRes.ok) {
            return OpResult::failure("Row " + std::to_string(rowNum) + ": " + rangeRes.message);
        }
        outValues[idx] = val;
        seen[idx] = true;
    }

    for (std::size_t i = 0; i < PARAM_COUNT; ++i) {
        if (!seen[i]) {
            return OpResult::failure(std::string("Incomplete saved config: missing parameter ")
                                     + ParameterTable::specByIndex(i).code + ".");
        }
    }
    return OpResult::success();
}

OpResult CsvHandler::restoreConfigFromFile(ConfigManager& manager,
                                           const std::string& operatorName,
                                           const std::string& filePath,
                                           const std::string& timestamp) {
    std::array<double, PARAM_COUNT> values{};
    OpResult loadRes = loadConfigFile(filePath, values);
    if (!loadRes.ok) {
        return OpResult::failure("Restore aborted (nothing applied): " + loadRes.message);
    }
    return manager.restoreConfig(values, operatorName, timestamp);
}

ImportSummary CsvHandler::importChanges(ConfigManager& manager, const std::string& filePath) {
    ImportSummary summary;
    std::ifstream in(filePath);
    if (!in.is_open()) {
        summary.errorMessage = "Cannot open changes CSV file: " + filePath;
        return summary;
    }
    summary.fileOpened = true;

    std::string line;
    if (!std::getline(in, line)) {
        summary.errorMessage = "Changes CSV file is empty: " + filePath;
        return summary;
    }

    const auto header = splitCsvLine(line);
    if (header.size() != 5 || header[0] != "parameter_id" || header[1] != "old_value"
        || header[2] != "new_value" || header[3] != "timestamp" || header[4] != "operator") {
        summary.errorMessage = "Invalid header (expected parameter_id,old_value,new_value,timestamp,operator).";
        return summary;
    }

    std::size_t rowNum = 1;
    while (std::getline(in, line)) {
        ++rowNum;
        if (Validation::trim(line).empty()) {
            continue;
        }
        ++summary.totalRows;

        const auto fields = splitCsvLine(line);
        if (fields.size() != 5) {
            summary.rejected.push_back(RejectedRow{rowNum, "Expected 5 columns."});
            continue;
        }

        ParameterId id = ParameterId::SPD;
        if (!ParameterTable::parseId(fields[0], id)) {
            summary.rejected.push_back(RejectedRow{rowNum, "Unknown parameter ID '" + fields[0] + "'."});
            continue;
        }

        double oldVal = 0.0;
        double newVal = 0.0;
        if (!Validation::parseFiniteDouble(fields[1], oldVal)) {
            summary.rejected.push_back(RejectedRow{rowNum, "Invalid old_value '" + fields[1] + "'."});
            continue;
        }
        if (!Validation::parseFiniteDouble(fields[2], newVal)) {
            summary.rejected.push_back(RejectedRow{rowNum, "Invalid new_value '" + fields[2] + "'."});
            continue;
        }

        const OpResult tsRes = Validation::validateTimestamp(fields[3]);
        if (!tsRes.ok) {
            summary.rejected.push_back(RejectedRow{rowNum, tsRes.message});
            continue;
        }

        const double currentVal = manager.getValue(id);
        if (!Validation::nearlyEqual(oldVal, currentVal)) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "old_value (" << oldVal << ") does not match current "
                << ParameterTable::spec(id).code << " value (" << currentVal << ").";
            summary.rejected.push_back(RejectedRow{rowNum, oss.str()});
            continue;
        }

        OpResult res = manager.setParameter(id, newVal, fields[4], fields[3]);
        if (!res.ok) {
            summary.rejected.push_back(RejectedRow{rowNum, res.message});
            continue;
        }
        ++summary.appliedRows;
    }

    return summary;
}
