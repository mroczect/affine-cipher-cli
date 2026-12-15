CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
BIN := build/galonku_flow
TOOL := ../../build/cipher_tool

.PHONY: all clean test test-check

all: $(BIN)

build:
	mkdir -p build

$(BIN): main.cpp | build
	$(CXX) $(CXXFLAGS) -o $@ $<

test-check:
	@test -x $(TOOL) || { echo "ERROR: $(TOOL) missing. Run 'make' from repo root first."; exit 1; }

test: $(BIN) test-check
	@bash run_tests.sh $(BIN)

clean:
	rm -rf build
