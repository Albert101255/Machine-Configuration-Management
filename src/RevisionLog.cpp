#include "RevisionLog.hpp"

#include <stdexcept>

RevisionLog::RevisionLog(std::size_t capacity)
    : buffer_(capacity),
      capacity_(capacity),
      head_(0),
      count_(0),
      evicted_(0) {
    if (capacity_ == 0) {
        throw std::invalid_argument("RevisionLog capacity must be greater than zero");
    }
}

void RevisionLog::record(const Change& event) {
    if (count_ < capacity_) {
        const std::size_t writeIndex = (head_ + count_) % capacity_;
        buffer_[writeIndex] = event;
        ++count_;
    } else {
        buffer_[head_] = event;
        head_ = (head_ + 1) % capacity_;
        ++evicted_;
    }
}

std::vector<Change> RevisionLog::getAllOldestFirst() const {
    std::vector<Change> out;
    out.reserve(count_);
    for (std::size_t i = 0; i < count_; ++i) {
        out.push_back(buffer_[(head_ + i) % capacity_]);
    }
    return out;
}
