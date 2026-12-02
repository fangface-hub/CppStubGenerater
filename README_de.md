[English](README.md) | [日本語](README_ja.md) | Deutsch | [Français](README_fr.md) | [Italiano](README_it.md) | [한국어](README_ko.md) | [简体中文](README_zh.md)

# CppStubGenerater
Stub-Generator für C++-Unit-Tests nach der Technik aus
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips).

- Geschrieben in C++17
- Der Code wird mit Clang LibTooling analysiert; Compiler-Optionen nach `--` werden unverändert weitergereicht
- Die Ausgabe wird aus Jinja2-Vorlagen mit [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) erzeugt

## Build

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(Falls CMake LLVM/Clang nicht findet, `-DLLVM_DIR=... -DClang_DIR=...` ergänzen.)

## Verwendung

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

Handbuchseite: `man cppstubgen` (`docs/man1/cppstubgen.1`; Übersetzungen in `docs/<lang>/man1/`).

Alles nach `--` geht unverändert an Clang (oder `-p <Build-Verzeichnis>` mit einer `compile_commands.json`).
Erzeugt werden `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp` (die unveränderte SUT-Implementierung, kompiliert mit eingeschleustem `virtual`).
`SUTStub` erbt von `SUT`; jede Methode (auch protected/private) lässt sich zwischen Original und Stub umschalten (`SetUseReal`, `SetStubReturn`). Siehe `examples/`.

| Option | Standard | Bedeutung |
|---|---|---|
| `--class` | (`--class` oder `--function` erforderlich) | Zu stubbende Klasse |
| `--function` | | Zu stubbende freie Funktion, alle Überladungen (qualifizierter oder unqualifizierter Name) |
| `--output-dir` | `.` | Ausgabeverzeichnis |
| `--template-dir` | installierte Vorlagen, sonst `templates/` | Vorlagenverzeichnis |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | Vorlagennamen |
| `--suffix` | `Stub` | Suffix des Stub-Klassennamens |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | Dateiendungen der Ausgabe |
| `--real-template` | `stub_real.cpp.j2` | Vorlagenname für SUTReal |
| `--sut-source` | SUT-Header mit `.cpp` | Name für das `#include` der Implementierung |
| `--sut-header` | Datei mit der Klassendeklaration | Name im `#include` |

Vorlagenvariablen: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes` und `methods` (`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

Einschränkungen: nicht-statische, nicht-template, nicht-operator, nicht-final und nicht rein virtuelle Methoden (public, protected und private). Der Zugriff wird im Test-Build per `#define private public` geöffnet.

Namespaces: Klassen in Namespaces werden unterstützt (`--class=ns::Foo` oder `--class=Foo`). Die Stub-Klasse wird im globalen Namespace erzeugt, und `#define Foo FooStub` am Ende des Headers ersetzt nach dem Include jedes Token `Foo`, auch gleichnamige Klassen in anderen Namespaces.

Freie Funktionen: `--function=util::Read` erzeugt `ReadStub.h` / `ReadStub.cpp` (keine `Real`-Datei). `ReadStub` wird für jede Überladung im Namespace der Funktion deklariert, und `#define Read ReadStub` am Ende des Headers lenkt Aufrufe in Code, der mit `--include ReadStub.h` kompiliert wird, auf den Stub um. Rückgabewerte setzt man mit `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` (`Call`, `Call_1`, ... je Überladung), `Reset()` löscht sie. Die echte Funktion wird nie aufgerufen. Statische, Template-, variadische, Operator- und Funktionen in anonymen Namespaces werden nicht gestubbt. Die Token-Einschränkung wie bei Klassen gilt auch hier. Siehe `examples/`.

## Abhängigkeiten und Lizenzen

Lizenz dieses Projekts: siehe `LICENSE`. Die Lizenztexte der Abhängigkeiten liegen in `third_party_licenses/`.

| Abhängigkeit | Version | Lizenz | In `cppstubgen` gelinkt | Lizenzdatei |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org) (LibTooling, `libclang-cpp`, `libLLVM`) | 18.x (Systempaket) | Apache-2.0 with LLVM Exceptions | ja (dynamisch) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) (Git-Submodul) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | ja (statisch) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt) (von Jinja2Cpp geladen) | 12.2.0 | MIT | ja | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite) (geladen) | 0.10.0 | BSL-1.0 | ja | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float) (geladen) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0 (unter MIT verwendet) | ja | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense, lexertk, value-types, Unicode-Daten (in Jinja2Cpp enthalten) | siehe Hinweise | MIT / Unicode | ja | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

Build-Werkzeuge (CMake, g++) werden nicht mit `cppstubgen` ausgeliefert.

## CI/CD und Versionierung

- `VERSION` enthält die einzige Version im Format `X.Y.Z` (wird auch von `cppstubgen --version` ausgegeben).
- `.github/workflows/ci.yml`: baut und führt `ctest` aus (End-to-End-Test: Generieren, Kompilieren und Ausführen von `examples/`) bei Pushes auf `main` und bei Pull Requests.
- `.github/workflows/release.yml` (manuell, `workflow_dispatch`): prüft `VERSION`, baut, testet, erstellt ein DEB und ein tar.gz, setzt den Tag `vX.Y.Z` auf den gebauten Commit (Fehler, wenn der Tag auf einen anderen Commit zeigt) und erstellt ein GitHub-Release mit Notizen aus `git log`.
  Release: `VERSION` erhöhen, nach `main` mergen, den Workflow starten.
