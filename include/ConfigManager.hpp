#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include "Change.hpp"
#include "CircularStack.hpp"
#include "Parameter.hpp"
#include "RevisionLog.hpp"
#include "Validation.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

class ConfigManager {
public:
    static constexpr std::size_t kHistoryCapacity = 100;

    explicit ConfigManager(std::size_t historyCapacity = kHistoryCapacity);

    double getValue(ParameterId id) const;
    const std::array<double, PARAM_COUNT>& getAllValues() const { return values_; }

    OpResult setParameter(ParameterId id,
                          double newValue,
                          const std::string& operatorName,
                          const std::string& timestamp);

    OpResult setParameterByCode(const std::string& paramCode,
                                double newValue,
                                const std::string& operatorName,
                                const std::string& timestamp);

    OpResult undo(const std::string& operatorName, const std::string& timestamp);
    OpResult redo(const std::string& operatorName, const std::string& timestamp);

    // Atomic restore: validates all 4 parameters first, then applies all changed
    // values as a single Change so one undo reverses the entire restore.
    OpResult restoreConfig(const std::array<double, PARAM_COUNT>& newValues,
                           const std::string& operatorName,
                           const std::string& timestamp);

    std::size_t undoCount() const { return undoStack_.size(); }
    std::size_t redoCount() const { return redoStack_.size(); }
    std::size_t undoEvictedCount() const { return undoStack_.evictedCount(); }
    std::vector<Change> revisionHistory() const { return revisionLog_.getAllOldestFirst(); }
    const RevisionLog& revisionLog() const { return revisionLog_; }

    static std::string currentTimestamp();

private:
    std::array<double, PARAM_COUNT> values_;
    CircularStack<Change> undoStack_;
    CircularStack<Change> redoStack_;
    RevisionLog revisionLog_;
};

#endif // CONFIG_MANAGER_HPP
