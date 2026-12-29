#include "ConfigManager.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

ConfigManager::ConfigManager(std::size_t historyCapacity)
    : values_(ParameterTable::defaults()),
      undoStack_(historyCapacity),
      redoStack_(historyCapacity),
      revisionLog_(historyCapacity) {}

double ConfigManager::getValue(ParameterId id) const {
    return values_[ParameterTable::toIndex(id)];
}

OpResult ConfigManager::setParameter(ParameterId id,
                                     double newValue,
                                     const std::string& operatorName,
                                     const std::string& timestamp) {
    const std::size_t idx = ParameterTable::toIndex(id);
    const double current = values_[idx];

    OpResult check = Validation::validateChange(id, newValue, current, operatorName);
    if (!check.ok) {
        // Rejected changes must never mutate state or clear redo.
        return check;
    }

    const std::string cleanOp = Validation::trim(operatorName);
    const std::string ts = timestamp.empty() ? currentTimestamp() : timestamp;

    Change change(ts, cleanOp, ActionType::SET);
    change.addDelta(id, current, newValue);

    values_[idx] = newValue;
    undoStack_.push(change);
    redoStack_.clear(); // Redo is only cleared after a successful new change.
    revisionLog_.record(change);

    return OpResult::success("Updated " + change.summarize());
}

OpResult ConfigManager::setParameterByCode(const std::string& paramCode,
                                           double newValue,
                                           const std::string& operatorName,
                                           const std::string& timestamp) {
    ParameterId id = ParameterId::SPD;
    if (!ParameterTable::parseId(paramCode, id)) {
        return OpResult::failure("Unknown parameter ID: " + paramCode);
    }
    return setParameter(id, newValue, operatorName, timestamp);
}

OpResult ConfigManager::undo(const std::string& operatorName,
                             const std::string& timestamp) {
    OpResult opCheck = Validation::validateOperator(operatorName);
    if (!opCheck.ok) {
        return opCheck;
    }

    Change change;
    if (!undoStack_.pop(change)) {
        return OpResult::failure("Nothing to undo.");
    }

    for (std::size_t i = 0; i < change.entryCount(); ++i) {
        const auto& d = change.deltas()[i];
        values_[ParameterTable::toIndex(d.id)] = d.oldValue;
    }
    redoStack_.push(change);

    const std::string ts = timestamp.empty() ? currentTimestamp() : timestamp;
    Change audit(ts, Validation::trim(operatorName), ActionType::UNDO);
    for (std::size_t i = 0; i < change.entryCount(); ++i) {
        const auto& d = change.deltas()[i];
        // Record the applied direction (newValue -> oldValue) in the audit log.
        audit.addDelta(d.id, d.newValue, d.oldValue);
    }
    revisionLog_.record(audit);

    return OpResult::success("Undid " + std::string(Change::actionTypeToString(change.actionType()))
                             + ": " + audit.summarize());
}

OpResult ConfigManager::redo(const std::string& operatorName,
                             const std::string& timestamp) {
    OpResult opCheck = Validation::validateOperator(operatorName);
    if (!opCheck.ok) {
        return opCheck;
    }

    Change change;
    if (!redoStack_.pop(change)) {
        return OpResult::failure("Nothing to redo.");
    }

    for (std::size_t i = 0; i < change.entryCount(); ++i) {
        const auto& d = change.deltas()[i];
        values_[ParameterTable::toIndex(d.id)] = d.newValue;
    }
    undoStack_.push(change);

    const std::string ts = timestamp.empty() ? currentTimestamp() : timestamp;
    Change audit(ts, Validation::trim(operatorName), ActionType::REDO);
    for (std::size_t i = 0; i < change.entryCount(); ++i) {
        const auto& d = change.deltas()[i];
        audit.addDelta(d.id, d.oldValue, d.newValue);
    }
    revisionLog_.record(audit);

    return OpResult::success("Redid " + std::string(Change::actionTypeToString(change.actionType()))
                             + ": " + audit.summarize());
}

OpResult ConfigManager::restoreConfig(const std::array<double, PARAM_COUNT>& newValues,
                                      const std::string& operatorName,
                                      const std::string& timestamp) {
    OpResult opCheck = Validation::validateOperator(operatorName);
    if (!opCheck.ok) {
        return opCheck;
    }
    // Validate every parameter before applying anything (atomic restore).
    OpResult cfgCheck = Validation::validateFullConfig(newValues);
    if (!cfgCheck.ok) {
        return OpResult::failure("Restore aborted (nothing applied): " + cfgCheck.message);
    }

    const std::string ts = timestamp.empty() ? currentTimestamp() : timestamp;
    Change change(ts, Validation::trim(operatorName), ActionType::RESTORE);
    for (std::size_t i = 0; i < PARAM_COUNT; ++i) {
        if (!Validation::nearlyEqual(values_[i], newValues[i])) {
            change.addDelta(static_cast<ParameterId>(i), values_[i], newValues[i]);
        }
    }

    if (change.entryCount() == 0) {
        return OpResult::failure("Saved configuration already matches current values (no change).");
    }

    for (std::size_t i = 0; i < change.entryCount(); ++i) {
        const auto& d = change.deltas()[i];
        values_[ParameterTable::toIndex(d.id)] = d.newValue;
    }
    undoStack_.push(change);
    redoStack_.clear();
    revisionLog_.record(change);

    return OpResult::success("Restored configuration as one change: " + change.summarize());
}

std::string ConfigManager::currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &tt);
#else
    localtime_r(&tt, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}
