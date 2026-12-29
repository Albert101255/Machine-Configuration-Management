#include "Parameter.hpp"

#include <cctype>

namespace {

// Single place where parameter IDs, units, inclusive limits, and defaults live.
const std::array<ParameterSpec, PARAM_COUNT> kSpecs = {{
    {ParameterId::SPD, "SPD", "Speed",       "rpm",    0.0, 3000.0, 1500.0},
    {ParameterId::TRQ, "TRQ", "Torque",      "Nm",     0.0,  500.0,  200.0},
    {ParameterId::PRS, "PRS", "Pressure",    "bar",    0.0,   10.0,    5.0},
    {ParameterId::TMP, "TMP", "Temperature", "deg C", 20.0,  250.0,   80.0}
}};

std::string toUpperTrimmed(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start]))) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1]))) {
        --end;
    }
    std::string out;
    out.reserve(end - start);
    for (std::size_t i = start; i < end; ++i) {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(raw[i]))));
    }
    return out;
}

} // namespace

const std::array<ParameterSpec, PARAM_COUNT>& ParameterTable::all() {
    return kSpecs;
}

const ParameterSpec& ParameterTable::spec(ParameterId id) {
    return kSpecs[toIndex(id)];
}

const ParameterSpec& ParameterTable::specByIndex(std::size_t index) {
    return kSpecs[index];
}

bool ParameterTable::parseId(const std::string& code, ParameterId& outId) {
    const std::string normalized = toUpperTrimmed(code);
    for (const auto& s : kSpecs) {
        if (normalized == s.code) {
            outId = s.id;
            return true;
        }
    }
    return false;
}

std::size_t ParameterTable::toIndex(ParameterId id) {
    return static_cast<std::size_t>(id);
}

std::array<double, PARAM_COUNT> ParameterTable::defaults() {
    std::array<double, PARAM_COUNT> vals{};
    for (std::size_t i = 0; i < PARAM_COUNT; ++i) {
        vals[i] = kSpecs[i].defaultVal;
    }
    return vals;
}
