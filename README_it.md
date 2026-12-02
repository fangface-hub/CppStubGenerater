[English](README.md) | [日本語](README_ja.md) | [Deutsch](README_de.md) | [Français](README_fr.md) | Italiano | [한국어](README_ko.md) | [简体中文](README_zh.md)

# CppStubGenerater
Generatore di stub per i test unitari C++, basato sulla tecnica di
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips).

- Scritto in C++17
- Il codice viene analizzato con Clang LibTooling; le opzioni del compilatore dopo `--` sono passate invariate
- L'output è generato da modelli Jinja2 con [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)

## Compilazione

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(Aggiungere `-DLLVM_DIR=... -DClang_DIR=...` se CMake non trova LLVM/Clang.)

## Utilizzo

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

Pagina di manuale: `man cppstubgen` (`docs/man1/cppstubgen.1`; traduzioni in `docs/<lang>/man1/`).

Tutto ciò che segue `--` viene passato a Clang così com'è (oppure usare `-p <directory di build>` con un `compile_commands.json`).
File generati: `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp` (l'implementazione del SUT non modificata, compilata con `virtual` iniettato).
`SUTStub` deriva da `SUT`; ogni metodo (anche protected/private) può essere commutato tra reale e stub (`SetUseReal`, `SetStubReturn`). Vedere `examples/`.

| Opzione | Predefinito | Significato |
|---|---|---|
| `--class` | (obbligatoria `--class` o `--function`) | classe di cui creare lo stub |
| `--function` | | funzione libera di cui creare lo stub, tutti gli overload (nome qualificato o no) |
| `--output-dir` | `.` | directory di output |
| `--template-dir` | modelli installati, altrimenti `templates/` | directory dei modelli |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | nomi dei modelli |
| `--suffix` | `Stub` | suffisso del nome della classe stub |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | estensioni dei file generati |
| `--real-template` | `stub_real.cpp.j2` | nome del modello SUTReal |
| `--sut-source` | header del SUT con `.cpp` | nome usato per `#include` dell'implementazione |
| `--sut-header` | file che dichiara la classe | nome usato nell'`#include` |

Variabili dei modelli: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes` e `methods` (`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

Limitazioni: metodi non statici, non template, non operatori, non final e non virtuali puri (public, protected e private). L'accesso viene aperto nella build di test con `#define private public`.

Namespace: le classi nei namespace sono supportate (`--class=ns::Foo` o `--class=Foo`). La classe stub viene generata nel namespace globale e `#define Foo FooStub` a fine header sostituisce ogni token `Foo` dopo l'include, comprese le classi omonime di altri namespace.

Funzioni libere: `--function=util::Read` genera `ReadStub.h` / `ReadStub.cpp` (nessun file `Real`). `ReadStub` è dichiarata per ogni overload nel namespace della funzione e `#define Read ReadStub` a fine header reindirizza allo stub le chiamate del codice compilato con `--include ReadStub.h`. I valori di ritorno si impostano con `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` (`Call`, `Call_1`, ... per overload) e `Reset()` li azzera. La funzione reale non viene mai chiamata. Funzioni static, template, variadiche, operatori e in namespace anonimi non vengono sostituite. Vale la stessa limitazione sui token delle classi. Vedi `examples/`.

## Dipendenze e licenze

Licenza del progetto: vedere `LICENSE`. I testi delle licenze delle dipendenze sono in `third_party_licenses/`.

| Dipendenza | Versione | Licenza | Collegata a `cppstubgen` | File di licenza |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org) (LibTooling, `libclang-cpp`, `libLLVM`) | 18.x (pacchetto di sistema) | Apache-2.0 with LLVM Exceptions | sì (dinamico) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) (sottomodulo git) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | sì (statico) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt) (scaricato da Jinja2Cpp) | 12.2.0 | MIT | sì | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite) (scaricato) | 0.10.0 | BSL-1.0 | sì | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float) (scaricato) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0 (usata con MIT) | sì | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense, lexertk, value-types, dati Unicode (inclusi in Jinja2Cpp) | vedere le note | MIT / Unicode | sì | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

Gli strumenti di build (CMake, g++) non sono distribuiti con `cppstubgen`.

## CI/CD e versionamento

- `VERSION` contiene l'unica versione nel formato `X.Y.Z` (riportata anche da `cppstubgen --version`).
- `.github/workflows/ci.yml`: compila ed esegue `ctest` (test end-to-end: generazione, compilazione ed esecuzione di `examples/`) a ogni push su `main` e per le pull request.
- `.github/workflows/release.yml` (manuale, `workflow_dispatch`): convalida `VERSION`, compila, collauda, crea un DEB e un tar.gz, applica il tag `vX.Y.Z` al commit compilato (errore se il tag punta altrove) e crea una release GitHub con note ricavate da `git log`.
  Per rilasciare: incrementare `VERSION`, fare il merge in `main`, avviare il workflow.
