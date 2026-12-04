# RealmForge V2 build. Targets: all (default), test, clean
CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2

LIB_SRCS := $(wildcard src/character/*.cpp src/engine/*.cpp src/inventory_items/*.cpp src/world/*.cpp)
LIB_OBJS := $(patsubst src/%.cpp,build/%.o,$(LIB_SRCS))

all: realmforge

realmforge: build/main.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/tests.o: tests/test_main.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

run_tests: build/tests.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: run_tests
	./run_tests

clean:
	rm -rf build realmforge run_tests

.PHONY: all test clean
