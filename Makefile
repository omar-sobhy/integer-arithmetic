CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -O3 -I. -pthread
LDLIBS := -lgmpxx -lgmp -ltbb -pthread

BUILD_DIR := build

TEST_SRCS := tests/main.cpp $(wildcard tests/fixtures/*.cpp)
TEST_OBJS := $(addprefix $(BUILD_DIR)/,$(TEST_SRCS:.cpp=.o))
TEST_LDLIBS := -lcppunit $(LDLIBS)

TEST_BIN := $(BUILD_DIR)/run_tests

BENCH_SRCS := src/benchmark.cpp
BENCH_OBJS := $(addprefix $(BUILD_DIR)/,$(BENCH_SRCS:.cpp=.o))

BENCH_BIN := $(BUILD_DIR)/benchmark

.PHONY: clean test bench

test: $(TEST_BIN)
	./$(TEST_BIN)

bench: $(BENCH_BIN)
	./$(BENCH_BIN)

$(TEST_BIN): $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(TEST_LDLIBS)

$(BENCH_BIN): $(BENCH_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD_DIR)
