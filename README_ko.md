[English](README.md) | [日本語](README_ja.md) | [Deutsch](README_de.md) | [Français](README_fr.md) | [Italiano](README_it.md) | 한국어 | [简体中文](README_zh.md)

# CppStubGenerater
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips)의 스텁 설계 기법을 위한 C++ 단위 테스트 스텁 생성기입니다.

- C++17로 작성
- Clang LibTooling으로 코드를 분석하며, `--` 뒤의 컴파일러 옵션은 그대로 전달됩니다
- 출력은 [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)로 Jinja2 템플릿에서 생성합니다

## 빌드

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(CMake가 LLVM/Clang을 찾지 못하면 `-DLLVM_DIR=... -DClang_DIR=...`를 추가하세요.)

## 사용법

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

매뉴얼: `man cppstubgen` (`docs/man1/cppstubgen.1`, 번역본은 `docs/<lang>/man1/`).

`--` 뒤의 모든 인자는 Clang에 그대로 전달됩니다(`compile_commands.json`이 있으면 `-p <빌드 디렉터리>`도 사용 가능).
생성 파일: `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp`(수정하지 않은 SUT 구현을 `virtual`을 주입해 컴파일하는 파일).
`SUTStub`은 `SUT`를 상속하며, protected/private을 포함한 각 메서드를 실제 구현과 스텁 사이에서 전환할 수 있습니다(`SetUseReal`, `SetStubReturn`). `examples/`를 참고하세요.

| 옵션 | 기본값 | 의미 |
|---|---|---|
| `--class` | (`--class` 또는 `--function` 중 하나 필수) | 스텁으로 만들 클래스 |
| `--function` | | 스텁으로 만들 자유 함수(모든 오버로드, 정규화된 이름 또는 일반 이름) |
| `--output-dir` | `.` | 출력 디렉터리 |
| `--template-dir` | 설치된 템플릿, 없으면 `templates/` | 템플릿 디렉터리 |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | 템플릿 이름 |
| `--suffix` | `Stub` | 스텁 클래스 이름 접미사 |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | 출력 파일 확장자 |
| `--real-template` | `stub_real.cpp.j2` | SUTReal 템플릿 이름 |
| `--sut-source` | SUT 헤더 이름의 확장자를 `.cpp`로 바꾼 것 | 구현을 `#include`할 때 쓰는 이름 |
| `--sut-header` | 클래스를 선언한 파일 | `#include`에 쓰는 이름 |

템플릿 변수: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes`, `methods`(`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

제한: static, 템플릿, 연산자, final, 순수 가상이 아닌 메서드(public, protected, private)가 대상입니다. 접근 권한은 테스트 빌드에서 `#define private public`으로 개방합니다.

네임스페이스: 네임스페이스 안의 클래스를 지원합니다(`--class=ns::Foo` 또는 `--class=Foo`). 스텁 클래스는 전역 네임스페이스에 생성되며, 헤더 끝의 `#define Foo FooStub`이 include 이후의 모든 `Foo` 토큰을 치환합니다(다른 네임스페이스의 같은 이름 클래스 포함).

자유 함수: `--function=util::Read`는 `ReadStub.h` / `ReadStub.cpp`를 생성합니다(`Real` 파일 없음). 모든 오버로드의 `ReadStub`이 원래 함수와 같은 네임스페이스에 선언되고, 헤더 끝의 `#define Read ReadStub`으로 `--include ReadStub.h`로 컴파일한 코드의 호출이 스텁으로 향합니다. 반환값은 `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)`로 설정하고(오버로드별 `Call`, `Call_1`, ...) `Reset()`으로 해제합니다. 실제 함수는 호출되지 않습니다. static, 템플릿, 가변 인자, 연산자, 익명 네임스페이스의 함수는 대상이 아닙니다. 클래스와 같은 토큰 치환 주의가 적용됩니다. `examples/`를 참조하세요.

## 의존성과 라이선스

이 프로젝트의 라이선스는 `LICENSE`를 참고하세요. 의존성의 라이선스 전문은 `third_party_licenses/`에 있습니다.

| 의존성 | 버전 | 라이선스 | `cppstubgen`에 링크 | 라이선스 파일 |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org) (LibTooling, `libclang-cpp`, `libLLVM`) | 18.x (시스템 패키지) | Apache-2.0 with LLVM Exceptions | 예 (동적) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) (git 서브모듈) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | 예 (정적) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt) (Jinja2Cpp가 가져옴) | 12.2.0 | MIT | 예 | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite) (가져옴) | 0.10.0 | BSL-1.0 | 예 | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float) (가져옴) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0 (MIT 선택) | 예 | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense, lexertk, value-types, Unicode 데이터 (Jinja2Cpp에 포함) | 고지 문서 참조 | MIT / Unicode | 예 | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

빌드 도구(CMake, g++)는 `cppstubgen`과 함께 배포되지 않습니다.

## CI/CD와 버전 관리

- `VERSION`에는 `X.Y.Z` 형식의 버전 하나만 기재합니다(`cppstubgen --version`에도 표시됩니다).
- `.github/workflows/ci.yml`: `main`에 push하거나 PR을 올릴 때 빌드하고 `ctest`(`examples/`를 생성·컴파일·실행하는 엔드투엔드 테스트)를 실행합니다.
- `.github/workflows/release.yml`(수동, `workflow_dispatch`): `VERSION`을 검증하고 빌드·테스트한 뒤 DEB와 tar.gz를 만들고, 빌드한 커밋에 `vX.Y.Z` 태그를 붙입니다(태그가 다른 커밋을 가리키면 실패). `git log`로 만든 변경 내역과 함께 GitHub Release를 생성합니다.
  릴리스 방법: `VERSION`을 올리고 `main`에 병합한 뒤 워크플로를 실행합니다.
