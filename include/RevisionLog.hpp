#ifndef REVISION_LOG_HPP
#define REVISION_LOG_HPP

#include "Change.hpp"

#include <cstddef>
#include <vector>

// Separate bounded circular log retaining the last `capacity` events
// (SET, UNDO, REDO, RESTORE). Undo never deletes from this log; once full,
// new events overwrite the oldest entry.
class RevisionLog {
public:
    static constexpr std::size_t kDefaultCapacity = 100;

    explicit RevisionLog(std::size_t capacity = kDefaultCapacity);

    void record(const Change& event);
    std::vector<Change> getAllOldestFirst() const;

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    bool isEmpty() const { return count_ == 0; }
    std::size_t evictedCount() const { return evicted_; }

private:
    std::vector<Change> buffer_;
    std::size_t capacity_;
    std::size_t head_;
    std::size_t count_;
    std::size_t evicted_;
};

#endif // REVISION_LOG_HPP
