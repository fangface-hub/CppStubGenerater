[English](README.md) | [日本語](README_ja.md) | [Deutsch](README_de.md) | [Français](README_fr.md) | [Italiano](README_it.md) | [한국어](README_ko.md) | 简体中文

# CppStubGenerater
面向 [cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips) 桩设计技术的 C++ 单元测试桩生成器。

- 使用 C++17 编写
- 使用 Clang LibTooling 分析代码，`--` 之后的编译器选项会原样传递
- 输出由 [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) 根据 Jinja2 模板渲染

## 构建

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(如果 CMake 找不到 LLVM/Clang，请添加 `-DLLVM_DIR=... -DClang_DIR=...`。)

## 用法

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

手册页：`man cppstubgen`(`docs/man1/cppstubgen.1`，翻译版位于 `docs/<lang>/man1/`)。

`--` 之后的所有参数都会原样交给 Clang(有 `compile_commands.json` 时也可使用 `-p <构建目录>`)。
生成 `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp`(未修改的 SUT 实现，在注入 `virtual` 的情况下编译)。
`SUTStub` 继承自 `SUT`，其每个方法(包括 protected/private)都可以在真实实现与桩之间切换(`SetUseReal`、`SetStubReturn`)。参见 `examples/`。

| 选项 | 默认值 | 含义 |
|---|---|---|
| `--class` | (`--class` 与 `--function` 二选一) | 要生成桩的类 |
| `--function` | | 要生成桩的自由函数（所有重载，限定名或非限定名） |
| `--output-dir` | `.` | 输出目录 |
| `--template-dir` | 已安装的模板，否则为 `templates/` | 模板目录 |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | 模板名称 |
| `--suffix` | `Stub` | 桩类名后缀 |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | 输出文件扩展名 |
| `--real-template` | `stub_real.cpp.j2` | SUTReal 模板名称 |
| `--sut-source` | SUT 头文件名改为 `.cpp` | `#include` 实现文件时使用的名称 |
| `--sut-header` | 声明该类的文件 | `#include` 中使用的名称 |

模板变量：`class_name`、`qualified_class`、`stub_class`、`stub_header`、`sut_header`、
`virtual_names`、`slot_types`、`extra_includes`，以及 `methods`(`id`、`name`、`ret`、`params`、`args`、`slot_index`、
`quals`、`slot_type`、`is_void`)。

限制：仅处理非 static、非模板、非运算符、非 final、非纯虚的方法(public、protected 和 private)。访问权限在测试构建中通过 `#define private public` 开放。

命名空间：支持命名空间内的类（`--class=ns::Foo` 或 `--class=Foo`）。桩类生成在全局命名空间中，头文件末尾的 `#define Foo FooStub` 会替换 include 之后所有的 `Foo` 记号（包括其他命名空间中的同名类）。

自由函数：`--function=util::Read` 生成 `ReadStub.h` / `ReadStub.cpp`（没有 `Real` 文件）。每个重载的 `ReadStub` 都声明在原函数所在的命名空间中，头文件末尾的 `#define Read ReadStub` 使用 `--include ReadStub.h` 编译的代码中的调用转向桩。通过 `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` 设置返回值（每个重载依次为 `Call`、`Call_1`……），用 `Reset()` 清除。不会调用真实函数。static、模板、可变参数、运算符和匿名命名空间中的函数不会生成桩。与类相同的记号替换注意事项同样适用。参见 `examples/`。

## 依赖与许可证

本项目的许可证见 `LICENSE`。依赖项的许可证文本位于 `third_party_licenses/`。

| 依赖项 | 版本 | 许可证 | 链接进 `cppstubgen` | 许可证文件 |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org)(LibTooling、`libclang-cpp`、`libLLVM`) | 18.x(系统软件包) | Apache-2.0 with LLVM Exceptions | 是(动态) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)(git 子模块) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | 是(静态) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt)(由 Jinja2Cpp 获取) | 12.2.0 | MIT | 是 | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite)(获取) | 0.10.0 | BSL-1.0 | 是 | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float)(获取) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0(选用 MIT) | 是 | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense、lexertk、value-types、Unicode 数据(随 Jinja2Cpp 内置) | 见声明文件 | MIT / Unicode | 是 | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

构建工具(CMake、g++)不随 `cppstubgen` 分发。

## CI/CD 与版本管理

- `VERSION` 中只记录一个 `X.Y.Z` 格式的版本(`cppstubgen --version` 也会显示)。
- `.github/workflows/ci.yml`：在推送到 `main` 和提交 Pull Request 时构建并运行 `ctest`(对 `examples/` 进行生成、编译、运行的端到端测试)。
- `.github/workflows/release.yml`(手动，`workflow_dispatch`)：校验 `VERSION`，构建、测试，生成 DEB 和 tar.gz，在已构建的提交上打 `vX.Y.Z` 标签(若标签指向其他提交则失败)，并用 `git log` 生成更新说明来创建 GitHub Release。
  发布方法：提升 `VERSION`，合并到 `main`，运行该工作流。
