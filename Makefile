BUILD_DIR ?= build-coverage
LLVM_DIR  ?= /usr/lib/llvm-18/lib/cmake/llvm
CLANG_DIR ?= /usr/lib/llvm-18/lib/cmake/clang
JOBS      ?= $(shell nproc 2>/dev/null || echo 2)

.PHONY: all build test coverage clean

all: build

# Instrumented build (gcov) of the project's own sources.
build:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DSTUBGEN_COVERAGE=ON \
	  -DLLVM_DIR=$(LLVM_DIR) -DClang_DIR=$(CLANG_DIR)
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

# Run unit + e2e tests, then print the coverage report.
test: build
	find $(BUILD_DIR) -name '*.gcda' -delete
	ctest --test-dir $(BUILD_DIR) --output-on-failure
	$(MAKE) coverage

coverage:
	mkdir -p $(BUILD_DIR)/coverage
	gcovr --root . --object-directory $(BUILD_DIR) \
	  --filter 'src/' --exclude-throw-branches \
	  --print-summary --txt \
	  --html-details $(BUILD_DIR)/coverage/index.html
	@echo "HTML report: $(BUILD_DIR)/coverage/index.html"

clean:
	rm -rf $(BUILD_DIR)
