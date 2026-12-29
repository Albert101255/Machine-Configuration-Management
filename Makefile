CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer
ASAN_LIB := $(shell $(CXX) -print-file-name=libasan.so)

CORE_SRCS := src/Parameter.cpp src/Change.cpp src/Validation.cpp src/RevisionLog.cpp src/ConfigManager.cpp

.PHONY: all test test-san clean

all: test

test: tests/test_main.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) tests/test_main.cpp $(CORE_SRCS) -o build_tests
	./build_tests

test-san: tests/test_main.cpp $(CORE_SRCS)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) tests/test_main.cpp $(CORE_SRCS) -o build_tests_san
	LD_PRELOAD=$(ASAN_LIB) ./build_tests_san

clean:
	rm -f build_tests build_tests_san
