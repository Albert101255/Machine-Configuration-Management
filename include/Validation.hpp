#ifndef VALIDATION_HPP
#define VALIDATION_HPP

#include "Parameter.hpp"

#include <array>
#include <string>

struct OpResult {
    bool ok = false;
    std::string message;

    static OpResult success(const std::string& msg = "");
    static OpResult failure(const std::string& msg);
};

class Validation {
public:
    static constexpr double kEpsilon = 1e-9;

    static std::string trim(const std::string& text);
    static bool isFiniteNumber(double value);
    static bool nearlyEqual(double a, double b);

    // Parses an entire string as a finite decimal double (rejects hex like 0x10,
    // trailing junk, NaN, and Inf).
    static bool parseFiniteDouble(const std::string& text, double& outValue);

    // Validates strict "YYYY-MM-DD HH:MM:SS" format and real calendar ranges.
    static OpResult validateTimestamp(const std::string& timestamp);

    static OpResult validateOperator(const std::string& operatorName);
    static OpResult validateRange(ParameterId id, double value);
    static OpResult validateChange(ParameterId id,
                                   double newValue,
                                   double currentValue,
                                   const std::string& operatorName);
    static OpResult validateFullConfig(const std::array<double, PARAM_COUNT>& values);
};

#endif // VALIDATION_HPP
