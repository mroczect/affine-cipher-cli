.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

CXX ?= g++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
LDFLAGS ?=
SAN_FLAGS ?= -fsanitize=address,undefined -g -O0 -fno-omit-frame-pointer

BIN := build/cipher_tool
DEBUG_BIN := build/cipher_tool_debug
SRC := src/mod.cpp src/affine.cpp src/cli.cpp src/main.cpp
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC))

.PHONY: all clean debug test test-cli test-flow test-debug help

all: $(BIN)

build:
	mkdir -p $@

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/mod.o: src/mod.hpp
build/affine.o: src/affine.hpp src/mod.hpp
build/cli.o: src/cli.hpp src/affine.hpp src/mod.hpp
build/main.o: src/cli.hpp

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^

debug: | build
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) $(LDFLAGS) -o $(DEBUG_BIN) $(SRC)

test: test-cli test-flow

test-cli: $(BIN)
	bash tests/run_tests.sh $(BIN)

test-flow: $(BIN)
	$(MAKE) -C tests/galonku-flow test

# Run the command-line test suite against the sanitizer build.
test-debug: debug
	bash tests/run_tests.sh $(DEBUG_BIN)

help:
	@printf '%s\n' \
	  'Targets:' \
	  '  all         Build build/cipher_tool (default)' \
	  '  test        Run CLI and GalonKu integration tests (POSIX)' \
	  '  test-cli    Run CLI tests only (Linux, macOS, Windows/MSYS2)' \
	  '  test-flow   Run GalonKu integration tests (Linux/macOS)' \
	  '  debug       Build with AddressSanitizer and UBSan' \
	  '  test-debug  Run CLI tests against the sanitizer build' \
	  '  clean       Remove generated binaries'

clean:
	rm -rf build tests/galonku-flow/build
