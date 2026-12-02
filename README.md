# CppStubGenerater
C++ unit test stub generator for the technique in
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips).

- Written in C++17
- Code is analysed with Clang LibTooling; compiler options are passed through unchanged after `--`
- Output is rendered from Jinja2 templates with [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)

## Build

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(Add `-DLLVM_DIR=... -DClang_DIR=...` if CMake cannot find LLVM/Clang.)

## Usage

```sh
build/stubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

Everything after `--` is handed to Clang as-is (or use `-p <build dir>` with a `compile_commands.json`).
Generated: `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp` (the unmodified SUT implementation compiled with `virtual` injected), a `SUTStub` class deriving from `SUT` whose methods (including protected/private) can be
switched between real and stubbed (`SetUseReal`, `SetStubReturn`). See `examples/`.

| Option | Default | Meaning |
|---|---|---|
| `--class` | (required) | class to stub |
| `--output-dir` | `.` | output directory |
| `--template-dir` | `templates/` | template directory |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | template names |
| `--suffix` | `Stub` | stub class suffix |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | output extensions |
| `--real-template` | `stub_real.cpp.j2` | SUTReal template name |
| `--sut-source` | SUT header with `.cpp` | name used to `#include` the implementation |
| `--sut-header` | file declaring the class | name used in `#include` |

Template variables: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes`, and `methods` (`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

Limitations: non-static, non-template, non-operator, non-final, non-pure-virtual methods (public, protected and private). Access is opened in the test build with `#define private public`.
