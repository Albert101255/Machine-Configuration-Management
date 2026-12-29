#include "Validation.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

OpResult OpResult::success(const std::string& msg) {
    return OpResult{true, msg};
}

OpResult OpResult::failure(const std::string& msg) {
    return OpResult{false, msg};
}

std::string Validation::trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

bool Validation::isFiniteNumber(double value) {
    return std::isfinite(value);
}

bool Validation::nearlyEqual(double a, double b) {
    return std::fabs(a - b) <= kEpsilon;
}

bool Validation::parseFiniteDouble(const std::string& text, double& outValue) {
    const std::string cleaned = trim(text);
    if (cleaned.empty()) {
        return false;
    }
    char* endPtr = nullptr;
    const double val = std::strtod(cleaned.c_str(), &endPtr);
    if (endPtr == cleaned.c_str() || *endPtr != '\0') {
        return false;
    }
    if (!std::isfinite(val)) {
        return false;
    }
    outValue = val;
    return true;
}

OpResult Validation::validateOperator(const std::string& operatorName) {
    if (trim(operatorName).empty()) {
        return OpResult::failure("Operator name cannot be empty.");
    }
    return OpResult::success();
}

OpResult Validation::validateRange(ParameterId id, double value) {
    if (!isFiniteNumber(value)) {
        return OpResult::failure("Value must be finite (NaN/Infinity rejected).");
    }
    const auto& s = ParameterTable::spec(id);
    // Inclusive limits: min <= value <= max.
    if (value < s.minVal || value > s.maxVal) {
        std::ostringstream oss;
        oss << s.code << " value " << value << " is outside allowed range ["
            << s.minVal << ", " << s.maxVal << "] " << s.unit << ".";
        return OpResult::failure(oss.str());
    }
    return OpResult::success();
}

OpResult Validation::validateChange(ParameterId id,
                                    double newValue,
                                    double currentValue,
                                    const std::string& operatorName) {
    OpResult opCheck = validateOperator(operatorName);
    if (!opCheck.ok) {
        return opCheck;
    }
    OpResult rangeCheck = validateRange(id, newValue);
    if (!rangeCheck.ok) {
        return rangeCheck;
    }
    if (nearlyEqual(newValue, currentValue)) {
        const auto& s = ParameterTable::spec(id);
        return OpResult::failure(std::string(s.code) + " new value equals current value (no change).");
    }
    return OpResult::success();
}

OpResult Validation::validateFullConfig(const std::array<double, PARAM_COUNT>& values) {
    for (std::size_t i = 0; i < PARAM_COUNT; ++i) {
        const auto id = static_cast<ParameterId>(i);
        OpResult r = validateRange(id, values[i]);
        if (!r.ok) {
            return r;
        }
    }
    return OpResult::success();
}
