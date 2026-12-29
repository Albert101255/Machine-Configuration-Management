#include "CircularStack.hpp"

#include <cassert>
#include <iostream>

namespace {

void testEmptyStack() {
    CircularStack<int> s(5);
    assert(s.isEmpty());
    assert(!s.isFull());
    assert(s.size() == 0);
    assert(s.capacity() == 5);
    assert(s.evictedCount() == 0);

    int out = -1;
    assert(!s.peek(out));
    assert(!s.pop(out));
    assert(out == -1);
    std::cout << "[PASS] testEmptyStack\n";
}

void testPushPopLifo() {
    CircularStack<int> s(5);
    s.push(10);
    s.push(20);
    s.push(30);
    assert(s.size() == 3);
    assert(!s.isEmpty());

    int out = 0;
    assert(s.peek(out) && out == 30);
    assert(s.size() == 3); // peek must not remove

    assert(s.pop(out) && out == 30);
    assert(s.pop(out) && out == 20);
    assert(s.pop(out) && out == 10);
    assert(s.isEmpty());
    assert(!s.pop(out));
    std::cout << "[PASS] testPushPopLifo\n";
}

void testEvictionAtCapacityPlusOne() {
    CircularStack<int> s(100);
    for (int i = 1; i <= 100; ++i) {
        s.push(i);
    }
    assert(s.isFull());
    assert(s.size() == 100);
    assert(s.evictedCount() == 0);

    // 101st push must overwrite the oldest element (1)
    s.push(101);
    assert(s.size() == 100);
    assert(s.evictedCount() == 1);

    int out = 0;
    for (int expected = 101; expected >= 2; --expected) {
        assert(s.pop(out));
        assert(out == expected);
    }
    assert(s.isEmpty());
    assert(!s.pop(out));
    std::cout << "[PASS] testEvictionAtCapacityPlusOne\n";
}

void testMultipleWrapArounds() {
    CircularStack<int> s(4);
    // Push 1..15 so the ring wraps around multiple times
    for (int i = 1; i <= 15; ++i) {
        s.push(i);
    }
    assert(s.isFull());
    assert(s.size() == 4);
    assert(s.evictedCount() == 11);

    int out = 0;
    assert(s.pop(out) && out == 15);
    assert(s.pop(out) && out == 14);

    // Interleave pushes after popping from a wrapped state
    s.push(16);
    s.push(17);
    assert(s.isFull());
    assert(s.pop(out) && out == 17);
    assert(s.pop(out) && out == 16);
    assert(s.pop(out) && out == 13);
    assert(s.pop(out) && out == 12);
    assert(s.isEmpty());
    std::cout << "[PASS] testMultipleWrapArounds\n";
}

void testClearAndReuse() {
    CircularStack<int> s(3);
    s.push(1);
    s.push(2);
    s.push(3);
    s.push(4);
    s.clear();
    assert(s.isEmpty());
    assert(s.size() == 0);

    int out = 0;
    assert(!s.pop(out));
    s.push(99);
    assert(s.size() == 1);
    assert(s.peek(out) && out == 99);
    std::cout << "[PASS] testClearAndReuse\n";
}

void testStress100k() {
    CircularStack<int> s(100);
    for (int i = 0; i < 100000; ++i) {
        s.push(i);
    }
    assert(s.size() == 100);
    assert(s.evictedCount() == 99900);

    int out = 0;
    for (int expected = 99999; expected >= 99900; --expected) {
        assert(s.pop(out));
        assert(out == expected);
    }
    assert(s.isEmpty());
    std::cout << "[PASS] testStress100k\n";
}

} // namespace

int main() {
    testEmptyStack();
    testPushPopLifo();
    testEvictionAtCapacityPlusOne();
    testMultipleWrapArounds();
    testClearAndReuse();
    testStress100k();
    std::cout << "All Phase 2 CircularStack tests passed.\n";
    return 0;
}
