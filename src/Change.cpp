#include "Change.hpp"

#include <iomanip>
#include <sstream>

Change::Change(const std::string& timestamp,
               const std::string& operatorName,
               ActionType actionType)
    : timestamp_(timestamp),
      operatorName_(operatorName),
      actionType_(actionType) {}

bool Change::addDelta(ParameterId id, double oldValue, double newValue) {
    if (entryCount_ >= PARAM_COUNT) {
        return false;
    }
    deltas_[entryCount_] = ParamDelta{id, oldValue, newValue};
    ++entryCount_;
    return true;
}

const char* Change::actionTypeToString(ActionType type) {
    switch (type) {
        case ActionType::SET:     return "SET";
        case ActionType::UNDO:    return "UNDO";
        case ActionType::REDO:    return "REDO";
        case ActionType::RESTORE: return "RESTORE";
    }
    return "UNKNOWN";
}

std::string Change::summarize() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    for (std::size_t i = 0; i < entryCount_; ++i) {
        if (i > 0) {
            oss << "; ";
        }
        const auto& d = deltas_[i];
        const auto& s = ParameterTable::spec(d.id);
        oss << s.code << " " << d.oldValue << " -> " << d.newValue << " " << s.unit;
    }
    return oss.str();
}
