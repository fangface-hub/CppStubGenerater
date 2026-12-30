English | [日本語](README_ja.md) | [Deutsch](README_de.md) | [Français](README_fr.md) | [Italiano](README_it.md) | [한국어](README_ko.md) | [简体中文](README_zh.md)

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

## Test and coverage

`make test` builds with gcov instrumentation in `build-coverage/`, runs the unit tests (`tests/unit_tests.cpp`) and the end-to-end test, and prints a coverage summary (needs `gcovr` and `libgtest-dev`). The HTML report is written to `build-coverage/coverage/index.html`.

## Usage

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

Manual page: `man cppstubgen` (`docs/man1/cppstubgen.1`; translations in `docs/<lang>/man1/`).

Everything after `--` is handed to Clang as-is (or use `-p <build dir>` with a `compile_commands.json`).
Generated: `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp` (the unmodified SUT implementation compiled with `virtual` injected), a `SUTStub` class deriving from `SUT` whose methods (including protected/private) can be
switched between real and stubbed (`SetUseReal`, `SetStubReturn`). See `examples/`.

| Option | Default | Meaning |
|---|---|---|
| `--class` | (one of `--class` / `--function` is required) | class to stub |
| `--function` | | free function to stub, all overloads (qualified or unqualified name) |
| `--output-dir` | `.` | output directory |
| `--template-dir` | installed templates, else `templates/` | template directory |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | template names |
| `--suffix` | `Stub` | stub class suffix |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | output extensions |
| `--real-template` | `stub_real.cpp.j2` | SUTReal template name |
| `--sut-source` | SUT header with `.cpp` (skipped if that file does not exist next to the header, e.g. header-only classes) | name used to `#include` the implementation |
| `--sut-header` | file declaring the class | name used in `#include` |

Limitation: methods are made virtual with `#define Foo virtual Foo` while the header is included, so a
non-virtual method called by name from a body defined in the header (in-class or `inline`) cannot be
made virtual. Such methods are left out of the stub (not stubbed, always the real code) and the
generated stub header says so in a comment. To stub them, move the calling bodies to the `.cpp` file;
this also keeps coverage attributed to the real source.

```cpp
class Foo {
 public:
  int Calc(int x) { return Double(x) + 1; }  // Double is called here -> Double is not stubbed
  int Double(int v) { return v * 2; }
};
```

Template variables: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes`, and `methods` (`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

Limitations: non-static, non-template, non-operator, non-final, non-pure-virtual methods (public, protected and private). Access is opened in the test build with `#define private public`.

Namespaces: classes in namespaces are supported (`--class=ns::Foo` or `--class=Foo`). The stub class is generated in the global namespace and the header ends with `#define Foo FooStub`, which replaces every token `Foo` after the include, including same-named classes in other namespaces.

Free functions: `--function=util::Read` generates `ReadStub.h` / `ReadStub.cpp` (no `Real` file). `ReadStub` is declared in the function's namespace for every overload, and the header ends with `#define Read ReadStub`, so calls in code compiled with `--include ReadStub.h` reach the stub. Set return values with `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` (`Call`, `Call_1`, ... per overload) and clear them with `Reset()`. The real function is never called. Static, template, variadic, operator and anonymous-namespace functions are not stubbed. The same-token caveat as for classes applies. See `examples/`.

## Dependencies and licenses

This project's license: see `LICENSE`. License texts of the dependencies are in `third_party_licenses/`.

| Dependency | Version | License | Linked into `cppstubgen` | License file |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org) (LibTooling, `libclang-cpp`, `libLLVM`) | 18.x (system package) | Apache-2.0 with LLVM Exceptions | yes (dynamic) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) (git submodule) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | yes (static) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt) (fetched by Jinja2Cpp) | 12.2.0 | MIT | yes | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite) (fetched) | 0.10.0 | BSL-1.0 | yes | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float) (fetched) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0 (used under MIT) | yes | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense, lexertk, value-types, Unicode data (vendored in Jinja2Cpp) | see notices | MIT / Unicode | yes | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

Build tools (CMake, g++) are not distributed with `cppstubgen`.

## CI/CD and versioning

- `VERSION` holds the single `X.Y.Z` version (also reported by `cppstubgen --version`).
- `.github/workflows/ci.yml`: builds and runs `ctest` (end-to-end generate/compile/run of `examples/`) on pushes to `main` and on pull requests.
- `.github/workflows/docs.yml`: converts `docs/**/*.1` man pages to HTML and deploys them to GitHub Pages when documentation changes are pushed to `main` (or manually via `workflow_dispatch`). Set the repository's Pages source to **GitHub Actions**.
- `.github/workflows/release.yml` (manual `workflow_dispatch`): validates `VERSION`, builds, tests, packages a DEB and a tar.gz, tags `vX.Y.Z` on the built commit (fails if the tag points elsewhere) and creates a GitHub release with notes from `git log`.
  To release: bump `VERSION`, merge to `main`, run the workflow.

## Releases

The release workflow publishes `.deb`, `.rpm` and Windows `cppstubgen.exe` (plus a zip with runtime DLLs and templates).
Every asset is signed with cosign keyless (Sigstore, GitHub OIDC) and ships with a `*.sigstore.json` bundle. This does not remove Windows SmartScreen warnings. Verify with:

```
cosign verify-blob --bundle FILE.sigstore.json \
  --certificate-identity-regexp 'https://github.com/fangface-hub/CppStubGenerater/' \
  --certificate-oidc-issuer https://token.actions.githubusercontent.com FILE
```
