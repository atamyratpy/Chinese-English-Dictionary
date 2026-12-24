# Plain-Make build for environments without CMake.
#   make          build the CLI and the tests into ./build
#   make run      build and start the CLI
#   make test     build and execute the unit test suite
#   make clean    remove build artifacts

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
BUILD_DIR := build

CORE_SOURCES := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
CORE_OBJECTS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SOURCES))
HEADERS      := $(wildcard include/dictionary/*.hpp)

.PHONY: all run test clean

all: $(BUILD_DIR)/dictionary $(BUILD_DIR)/dictionary_tests

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)/data

$(BUILD_DIR)/%.o: src/%.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/dictionary: $(CORE_OBJECTS) $(BUILD_DIR)/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/dictionary_tests: $(CORE_OBJECTS) $(BUILD_DIR)/tests.o
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/main.o: src/main.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/tests.o: tests/tests.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(BUILD_DIR)/dictionary
	cd $(BUILD_DIR) && ./dictionary

test: $(BUILD_DIR)/dictionary_tests
	./$(BUILD_DIR)/dictionary_tests

clean:
	rm -rf $(BUILD_DIR)
