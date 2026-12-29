#ifndef CSV_HANDLER_HPP
#define CSV_HANDLER_HPP

#include "ConfigManager.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

struct RejectedRow {
    std::size_t rowNumber = 0;
    std::string reason;
};

struct ImportSummary {
    bool fileOpened = false;
    std::size_t totalRows = 0;
    std::size_t appliedRows = 0;
    std::vector<RejectedRow> rejected;
    std::string errorMessage;
};

class CsvHandler {
public:
    static constexpr const char* kDefaultSavedConfigPath = "data/saved_config.csv";
    static constexpr const char* kDefaultChangesCsvPath = "data/changes.csv";

    // Write the 4 current parameter values to CSV.
    static OpResult saveConfig(const ConfigManager& manager,
                               const std::string& filePath = kDefaultSavedConfigPath);

    // Read and validate the entire saved config CSV before touching manager.
    static OpResult loadConfigFile(const std::string& filePath,
                                   std::array<double, PARAM_COUNT>& outValues);

    // Atomic restore from saved CSV file.
    static OpResult restoreConfigFromFile(ConfigManager& manager,
                                          const std::string& operatorName,
                                          const std::string& filePath = kDefaultSavedConfigPath,
                                          const std::string& timestamp = "");

    // Import parameter_id,old_value,new_value,timestamp,operator rows.
    // Rejects rows whose old_value does not match current value (or any invalid row),
    // records the row number, and continues processing.
    static ImportSummary importChanges(ConfigManager& manager,
                                       const std::string& filePath = kDefaultChangesCsvPath);
};

#endif // CSV_HANDLER_HPP
