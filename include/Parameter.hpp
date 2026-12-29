#ifndef PARAMETER_HPP
#define PARAMETER_HPP

#include <array>
#include <cstddef>
#include <string>

enum class ParameterId : std::size_t {
    SPD = 0,
    TRQ = 1,
    PRS = 2,
    TMP = 3
};

constexpr std::size_t PARAM_COUNT = 4;

// Single source of truth for all parameter metadata and inclusive limits.
struct ParameterSpec {
    ParameterId id;
    const char* code;
    const char* name;
    const char* unit;
    double minVal;
    double maxVal;
    double defaultVal;
};

class ParameterTable {
public:
    static const std::array<ParameterSpec, PARAM_COUNT>& all();
    static const ParameterSpec& spec(ParameterId id);
    static const ParameterSpec& specByIndex(std::size_t index);
    static bool parseId(const std::string& code, ParameterId& outId);
    static std::size_t toIndex(ParameterId id);
    static std::array<double, PARAM_COUNT> defaults();
};

#endif // PARAMETER_HPP
