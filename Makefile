# GCC or Clang build. Windows/MSVC users: see README (CMake or cl commands).
#   make          build the application and all test/experiment programs
#   make test     run every test (C++ unit tests, unit square, CLI and integration)
#   make results  regenerate the exact check, timing benchmark, route checks and
#                 scaling/depot studies in build/
#   make figures  draw the report figures into build/figures (needs matplotlib)
#   make clean    remove build/
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
PYTHON   ?= python3
BUILD    := build
CORE     := src/location.cpp src/distance.cpp src/route.cpp src/nearest_neighbor.cpp \
            src/two_opt.cpp src/app.cpp
CORE_OBJ := $(CORE:src/%.cpp=$(BUILD)/%.o)
HEADERS  := $(wildcard src/*.hpp)
APP      := $(BUILD)/route_optimizer
TOOLS    := $(BUILD)/unit_tests $(BUILD)/square $(BUILD)/batch $(BUILD)/exact_check

.PHONY: all test results figures clean

all: $(APP) $(TOOLS)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp $(HEADERS) | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

$(APP): $(BUILD)/main.o $(CORE_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/unit_tests: tests/unit_tests.cpp $(CORE_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc tests/unit_tests.cpp $(CORE_OBJ) -o $@

$(BUILD)/square: tests/square.cpp $(CORE_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc tests/square.cpp $(CORE_OBJ) -o $@

$(BUILD)/batch: experiments/batch.cpp $(CORE_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc experiments/batch.cpp $(CORE_OBJ) -o $@

$(BUILD)/exact_check: experiments/exact_check.cpp $(CORE_OBJ) $(HEADERS)
	$(CXX) $(CXXFLAGS) -Isrc experiments/exact_check.cpp $(CORE_OBJ) -o $@

test: all
	./$(BUILD)/unit_tests
	./$(BUILD)/square
	$(PYTHON) tests/run_tests.py $(APP)
	$(PYTHON) tests/integration.py $(APP)

results: all
	./$(BUILD)/exact_check > $(BUILD)/exact.csv
	./$(BUILD)/batch > $(BUILD)/batch.csv
	$(PYTHON) experiments/summarize_batches.py $(BUILD)/batch.csv
	$(PYTHON) experiments/reproduce.py $(APP) --output-dir $(BUILD)/reproduced
	$(PYTHON) experiments/scaling.py $(APP) --output-dir $(BUILD)

figures: all
	$(PYTHON) experiments/plot_results.py $(APP) --output-dir $(BUILD)/figures

clean:
	rm -rf $(BUILD)
