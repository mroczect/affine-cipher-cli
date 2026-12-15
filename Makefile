CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
SAN_FLAGS := -fsanitize=address,undefined -g -O0 -fno-omit-frame-pointer

BIN := build/cipher_tool
DEBUG_BIN := build/cipher_tool_debug

SRC := src/mod.cpp src/affine.cpp src/cli.cpp src/main.cpp
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))

.PHONY: all clean debug test test-debug test-flow
	
all: $(BIN)

build:
	mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

debug: | build
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) -o $(DEBUG_BIN) $(SRC)

test: $(BIN)
	bash tests/run_tests.sh $(BIN)
	$(MAKE) -C tests/galonku-flow test

test-flow: $(BIN)
	$(MAKE) -C tests/galonku-flow
	@echo
	@echo "=== full flow: order 42 ==="
	@cd tests/galonku-flow && ./build/galonku_flow 42

test-debug: debug
	bash tests/run_tests.sh $(DEBUG_BIN)

clean:
	rm -rf build
