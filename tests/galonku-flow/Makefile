CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
BIN := build/galonku_flow
TOOL := ../../build/cipher_tool

SRC := src/main.cpp src/shell.cpp src/orders.cpp src/flow.cpp
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))

.PHONY: all clean test test-check

all: $(BIN)

build:
	mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -I src -c $< -o $@

# Header dependencies
build/main.o:  src/types.hpp src/utils.hpp src/cli.hpp src/flow.hpp src/orders.hpp
build/shell.o: src/types.hpp src/utils.hpp src/shell.hpp
build/orders.o: src/types.hpp src/utils.hpp src/orders.hpp
build/flow.o:  src/types.hpp src/utils.hpp src/shell.hpp src/orders.hpp src/flow.hpp

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

test-check:
	@test -x $(TOOL) || { echo "ERROR: $(TOOL) missing. Run 'make' from repo root first."; exit 1; }

test: $(BIN) test-check
	@bash run_tests.sh $(BIN)

clean:
	rm -rf build
