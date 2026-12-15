# Compiler and flags
#
# -std=c++20          Required for std::from_chars, std::optional, string_view
# -Wall -Wextra       Enable all standard + extra warnings
# -Wpedantic          Reject compiler-specific extensions
# -Werror             Treat warnings as errors — no silent bugs
# -O2                 Reasonable optimization without sacrificing debuggability
CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2

# Sanitizer flags for the debug target
#
# AddressSanitizer catches memory errors; UndefinedBehaviorSanitizer
# catches UB (signed overflow, null deref, etc.). Slower and larger
# binaries, but reliable for catching bugs in tests.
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

# Debug build with sanitizers. No -O2 so the sanitizers see the real flow.
debug: | build
	$(CXX) $(CXXFLAGS) $(SAN_FLAGS) -o $(DEBUG_BIN) $(SRC)

# Run the CLI test suite + the galonku-flow simulation test suite.
test: $(BIN)
	bash tests/run_tests.sh $(BIN)
	$(MAKE) -C tests/galonku-flow test

# Show one full flow as a demo. Useful for quick manual verification.
test-flow: $(BIN)
	$(MAKE) -C tests/galonku-flow
	@echo
	@echo "=== full flow: order 42 ==="
	@cd tests/galonku-flow && ./build/galonku_flow 42

# Run the CLI test suite against the sanitizer build.
test-debug: debug
	bash tests/run_tests.sh $(DEBUG_BIN)

clean:
	rm -rf build
