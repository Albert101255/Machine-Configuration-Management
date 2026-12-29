#ifndef REPORT_GENERATOR_HPP
#define REPORT_GENERATOR_HPP

#include "ConfigManager.hpp"

#include <string>

class ReportGenerator {
public:
    static constexpr const char* kDefaultReportPath = "docs/exported_report.txt";

    static std::string formatConfiguration(const ConfigManager& manager);
    static std::string formatRevisionHistory(const ConfigManager& manager);
    static std::string buildFullReport(const ConfigManager& manager);
    static OpResult exportReport(const ConfigManager& manager,
                                 const std::string& filePath = kDefaultReportPath);
};

#endif // REPORT_GENERATOR_HPP
