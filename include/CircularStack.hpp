#ifndef CIRCULAR_STACK_HPP
#define CIRCULAR_STACK_HPP

#include <cstddef>
#include <stdexcept>
#include <vector>

// Bounded stack built on a circular array.
// Chosen because push, pop, peek, clear, and evicting the oldest element
// when full are all O(1) with a single contiguous allocation.
template <typename T>
class CircularStack {
public:
    explicit CircularStack(std::size_t capacity)
        : buffer_(capacity),
          capacity_(capacity),
          head_(0),
          count_(0),
          evicted_(0) {
        if (capacity_ == 0) {
            throw std::invalid_argument("CircularStack capacity must be greater than zero");
        }
    }

    // Push a new item onto the top of the stack.
    // When full, we overwrite the oldest item at head_ and advance head_,
    // keeping memory bounded without shifting elements.
    void push(const T& item) {
        if (count_ < capacity_) {
            const std::size_t writeIndex = (head_ + count_) % capacity_;
            buffer_[writeIndex] = item;
            ++count_;
        } else {
            buffer_[head_] = item;
            head_ = (head_ + 1) % capacity_;
            ++evicted_;
        }
    }

    // Pop the newest (top) item into outItem. Returns false if empty.
    bool pop(T& outItem) {
        if (count_ == 0) {
            return false;
        }
        const std::size_t topIndex = (head_ + count_ - 1) % capacity_;
        outItem = buffer_[topIndex];
        --count_;
        return true;
    }

    // Read the newest (top) item without removing it. Returns false if empty.
    bool peek(T& outItem) const {
        if (count_ == 0) {
            return false;
        }
        const std::size_t topIndex = (head_ + count_ - 1) % capacity_;
        outItem = buffer_[topIndex];
        return true;
    }

    // Logical reset in O(1). Slots will simply be overwritten by future pushes.
    void clear() {
        head_ = 0;
        count_ = 0;
    }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == capacity_; }
    std::size_t evictedCount() const { return evicted_; }

private:
    std::vector<T> buffer_; // Contiguous storage allocated once at construction
    std::size_t capacity_;  // Fixed maximum number of retained elements
    std::size_t head_;      // Index of the oldest element currently stored
    std::size_t count_;     // Number of valid elements (0 .. capacity_)
    std::size_t evicted_;   // Total number of oldest elements overwritten
};

#endif // CIRCULAR_STACK_HPP
