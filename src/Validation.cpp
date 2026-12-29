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
    // std::strtod accepts hexadecimal floats (e.g. 0x10, 0x1.8p3) in C++17.
    // Reject them explicitly because operator setpoints must be decimal numbers.
    if (cleaned.find('x') != std::string::npos || cleaned.find('X') != std::string::npos) {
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

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}

int parseDigits(const std::string& s, std::size_t pos, std::size_t len) {
    int val = 0;
    for (std::size_t i = 0; i < len; ++i) {
        val = val * 10 + (s[pos + i] - '0');
    }
    return val;
}

} // namespace

OpResult Validation::validateTimestamp(const std::string& timestamp) {
    const std::string cleaned = trim(timestamp);
    if (cleaned.empty()) {
        return OpResult::failure("Timestamp cannot be empty (expected YYYY-MM-DD HH:MM:SS).");
    }
    if (cleaned.size() != 19 || cleaned[4] != '-' || cleaned[7] != '-'
        || cleaned[10] != ' ' || cleaned[13] != ':' || cleaned[16] != ':') {
        return OpResult::failure("Invalid timestamp format '" + cleaned
                                 + "' (expected YYYY-MM-DD HH:MM:SS).");
    }
    for (std::size_t i = 0; i < cleaned.size(); ++i) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(cleaned[i]))) {
            return OpResult::failure("Invalid timestamp format '" + cleaned
                                     + "' (non-digit character found).");
        }
    }

    const int year = parseDigits(cleaned, 0, 4);
    const int month = parseDigits(cleaned, 5, 2);
    const int day = parseDigits(cleaned, 8, 2);
    const int hour = parseDigits(cleaned, 11, 2);
    const int minute = parseDigits(cleaned, 14, 2);
    const int second = parseDigits(cleaned, 17, 2);

    if (year < 1) {
        return OpResult::failure("Invalid timestamp year in '" + cleaned + "'.");
    }
    if (month < 1 || month > 12) {
        return OpResult::failure("Invalid timestamp month in '" + cleaned + "'.");
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return OpResult::failure("Invalid timestamp day in '" + cleaned + "'.");
    }
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
        return OpResult::failure("Invalid timestamp time in '" + cleaned + "'.");
    }
    return OpResult::success();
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
