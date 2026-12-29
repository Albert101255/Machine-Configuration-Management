#ifndef CHANGE_HPP
#define CHANGE_HPP

#include "Parameter.hpp"

#include <array>
#include <cstddef>
#include <string>

enum class ActionType {
    SET,
    UNDO,
    REDO,
    RESTORE
};

struct ParamDelta {
    ParameterId id = ParameterId::SPD;
    double oldValue = 0.0;
    double newValue = 0.0;
};

// One user action. Holds up to 4 parameter deltas in a fixed array so a
// RESTORE that updates multiple parameters is still a single undoable Change.
// Note: timestamp_ and operatorName_ are std::string, so copying a Change can
// allocate on the heap if a string exceeds the small-string optimization buffer.
class Change {
public:
    Change() = default;
    Change(const std::string& timestamp,
           const std::string& operatorName,
           ActionType actionType);

    bool addDelta(ParameterId id, double oldValue, double newValue);

    const std::string& timestamp() const { return timestamp_; }
    const std::string& operatorName() const { return operatorName_; }
    ActionType actionType() const { return actionType_; }
    std::size_t entryCount() const { return entryCount_; }
    const std::array<ParamDelta, PARAM_COUNT>& deltas() const { return deltas_; }

    static const char* actionTypeToString(ActionType type);
    std::string summarize() const;

private:
    std::string timestamp_;
    std::string operatorName_;
    ActionType actionType_ = ActionType::SET;
    std::array<ParamDelta, PARAM_COUNT> deltas_{};
    std::size_t entryCount_ = 0;
};

#endif // CHANGE_HPP
