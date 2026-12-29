#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

// Candidate B: Bounded history implemented as a doubly linked list.
// Pushing when full drops the oldest node from head_ and appends at tail_.
// Achieves O(1) push/pop, but allocates on the heap per push and pays
// two pointer fields (prev + next) of overhead per node.
template <typename T>
class DoublyLinkedHistory {
public:
    struct Node {
        T data;
        Node* prev = nullptr;
        Node* next = nullptr;
        explicit Node(const T& item) : data(item) {}
    };

    explicit DoublyLinkedHistory(std::size_t capacity)
        : capacity_(capacity), head_(nullptr), tail_(nullptr), count_(0) {
        if (capacity_ == 0) {
            throw std::invalid_argument("DoublyLinkedHistory capacity must be > 0");
        }
    }

    ~DoublyLinkedHistory() { clear(); }

    DoublyLinkedHistory(const DoublyLinkedHistory&) = delete;
    DoublyLinkedHistory& operator=(const DoublyLinkedHistory&) = delete;

    void push(const T& item) {
        if (count_ == capacity_) {
            // Drop oldest from head
            Node* oldHead = head_;
            head_ = head_->next;
            if (head_ != nullptr) {
                head_->prev = nullptr;
            } else {
                tail_ = nullptr;
            }
            delete oldHead;
            --count_;
        }

        Node* node = new Node(item);
        node->prev = tail_;
        if (tail_ != nullptr) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++count_;
    }

    bool pop(T& outItem) {
        if (tail_ == nullptr) {
            return false;
        }
        Node* oldTail = tail_;
        outItem = oldTail->data;
        tail_ = oldTail->prev;
        if (tail_ != nullptr) {
            tail_->next = nullptr;
        } else {
            head_ = nullptr;
        }
        delete oldTail;
        --count_;
        return true;
    }

    bool peek(T& outItem) const {
        if (tail_ == nullptr) {
            return false;
        }
        outItem = tail_->data;
        return true;
    }

    void clear() {
        Node* cur = head_;
        while (cur != nullptr) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_ = nullptr;
        tail_ = nullptr;
        count_ = 0;
    }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == capacity_; }

    static std::size_t calculatedMemoryBytes(std::size_t capacity) {
        return sizeof(DoublyLinkedHistory<T>) + capacity * sizeof(Node);
    }

private:
    std::size_t capacity_;
    Node* head_;
    Node* tail_;
    std::size_t count_;
};

// Candidate C: Bounded history implemented as a plain array that shifts left
// when full. Simple and contiguous, but every push past capacity is O(N).
template <typename T>
class ShiftingArrayHistory {
public:
    explicit ShiftingArrayHistory(std::size_t capacity)
        : buffer_(capacity), capacity_(capacity), count_(0) {
        if (capacity_ == 0) {
            throw std::invalid_argument("ShiftingArrayHistory capacity must be > 0");
        }
    }

    void push(const T& item) {
        if (count_ < capacity_) {
            buffer_[count_] = item;
            ++count_;
        } else {
            // Shift all elements left by one to drop index 0 (oldest).
            for (std::size_t i = 1; i < capacity_; ++i) {
                buffer_[i - 1] = buffer_[i];
            }
            buffer_[capacity_ - 1] = item;
        }
    }

    bool pop(T& outItem) {
        if (count_ == 0) {
            return false;
        }
        --count_;
        outItem = buffer_[count_];
        return true;
    }

    bool peek(T& outItem) const {
        if (count_ == 0) {
            return false;
        }
        outItem = buffer_[count_ - 1];
        return true;
    }

    void clear() { count_ = 0; }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == capacity_; }

    static std::size_t calculatedMemoryBytes(std::size_t capacity) {
        return sizeof(ShiftingArrayHistory<T>) + capacity * sizeof(T);
    }

private:
    std::vector<T> buffer_;
    std::size_t capacity_;
    std::size_t count_;
};

struct BenchmarkResult {
    std::string structureName;
    std::size_t capacity = 0;
    double medianPushMs = 0.0;
    double medianCycleMs = 0.0;
    std::size_t calculatedMemoryBytes = 0;
};

class Benchmark {
public:
    static constexpr std::size_t kPushWorkload = 20000;
    static constexpr std::size_t kRunsPerCase = 5;
    static constexpr std::size_t kUndoRedoCycles = 50;
    static constexpr std::size_t kCycleDepth = 100;

    static std::vector<BenchmarkResult> runAll();
    static bool writeCsv(const std::vector<BenchmarkResult>& results,
                         const std::string& filePath = "docs/benchmark.csv");
    static std::string formatTable(const std::vector<BenchmarkResult>& results);
};

#endif // BENCHMARK_HPP
