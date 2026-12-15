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

# Cek binary cipher_tool sudah ada sebelum run
test-check:
	@if [ ! -x $(TOOL) ]; then \
		echo "ERROR: $(TOOL) not found. Run 'make' from repo root first."; \
		exit 1; \
	fi

test: $(BIN) test-check
	@echo "=== T1: full flow, order 42 ==="
	@./$(BIN) 42
	@echo
	@echo "=== T2: admin verify valid token ==="
	@./$(BIN) --verify GZX42
	@echo
	@echo "=== T3: admin verify tampered token ==="
	@./$(BIN) --verify HZX42 || true
	@echo
	@echo "=== T4: admin verify garbage ==="
	@./$(BIN) --verify XXXXX || true
	@echo
	@echo "=== T5: admin verify non-existent order ==="
	@./$(BIN) --verify GZX99 || true
	@echo
	@echo "=== T6: agent tries unknown order ==="
	@./$(BIN) 999 || true

clean:
	rm -rf build
