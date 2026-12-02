[English](README.md) | [日本語](README_ja.md) | [Deutsch](README_de.md) | Français | [Italiano](README_it.md) | [한국어](README_ko.md) | [简体中文](README_zh.md)

# CppStubGenerater
Générateur de stubs pour les tests unitaires C++, selon la technique de
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips).

- Écrit en C++17
- Le code est analysé avec Clang LibTooling ; les options du compilateur placées après `--` sont transmises telles quelles
- La sortie est produite à partir de modèles Jinja2 avec [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)

## Compilation

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(Ajoutez `-DLLVM_DIR=... -DClang_DIR=...` si CMake ne trouve pas LLVM/Clang.)

## Utilisation

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

Page de manuel : `man cppstubgen` (`docs/man1/cppstubgen.1` ; traductions dans `docs/<lang>/man1/`).

Tout ce qui suit `--` est transmis tel quel à Clang (ou utilisez `-p <répertoire de build>` avec un `compile_commands.json`).
Fichiers générés : `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp` (l'implémentation du SUT non modifiée, compilée avec `virtual` injecté).
`SUTStub` dérive de `SUT` ; chaque méthode (y compris protected/private) peut basculer entre l'implémentation réelle et le stub (`SetUseReal`, `SetStubReturn`). Voir `examples/`.

| Option | Défaut | Signification |
|---|---|---|
| `--class` | (`--class` ou `--function` obligatoire) | classe à remplacer par un stub |
| `--function` | | fonction libre à remplacer par un stub, toutes surcharges (nom qualifié ou non) |
| `--output-dir` | `.` | répertoire de sortie |
| `--template-dir` | modèles installés, sinon `templates/` | répertoire des modèles |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | noms des modèles |
| `--suffix` | `Stub` | suffixe du nom de la classe stub |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | extensions des fichiers générés |
| `--real-template` | `stub_real.cpp.j2` | nom du modèle SUTReal |
| `--sut-source` | en-tête du SUT avec `.cpp` | nom utilisé pour `#include` l'implémentation |
| `--sut-header` | fichier déclarant la classe | nom utilisé dans `#include` |

Variables de modèle : `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes` et `methods` (`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`).

Limites : méthodes non statiques, non template, non opérateur, non final et non virtuelles pures (public, protected et private). L'accès est ouvert dans le build de test avec `#define private public`.

Espaces de noms : les classes dans des espaces de noms sont prises en charge (`--class=ns::Foo` ou `--class=Foo`). La classe stub est générée dans l'espace de noms global et `#define Foo FooStub` en fin d'en-tête remplace tout jeton `Foo` après l'inclusion, y compris les classes homonymes d'autres espaces de noms.

Fonctions libres : `--function=util::Read` génère `ReadStub.h` / `ReadStub.cpp` (pas de fichier `Real`). `ReadStub` est déclarée pour chaque surcharge dans l'espace de noms de la fonction, et `#define Read ReadStub` en fin d'en-tête redirige vers le stub les appels du code compilé avec `--include ReadStub.h`. Les valeurs de retour se définissent avec `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` (`Call`, `Call_1`, ... par surcharge) et `Reset()` les efface. La vraie fonction n'est jamais appelée. Les fonctions static, template, variadiques, opérateurs et celles d'espaces de noms anonymes ne sont pas remplacées. La même limite sur les jetons que pour les classes s'applique. Voir `examples/`.

## Dépendances et licences

Licence du projet : voir `LICENSE`. Les textes des licences des dépendances sont dans `third_party_licenses/`.

| Dépendance | Version | Licence | Liée à `cppstubgen` | Fichier de licence |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org) (LibTooling, `libclang-cpp`, `libLLVM`) | 18.x (paquet système) | Apache-2.0 with LLVM Exceptions | oui (dynamique) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) (sous-module git) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | oui (statique) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt) (récupéré par Jinja2Cpp) | 12.2.0 | MIT | oui | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite) (récupéré) | 0.10.0 | BSL-1.0 | oui | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float) (récupéré) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0 (utilisé sous MIT) | oui | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense, lexertk, value-types, données Unicode (inclus dans Jinja2Cpp) | voir les notices | MIT / Unicode | oui | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

Les outils de build (CMake, g++) ne sont pas distribués avec `cppstubgen`.

## CI/CD et versionnage

- `VERSION` contient l'unique version au format `X.Y.Z` (également affichée par `cppstubgen --version`).
- `.github/workflows/ci.yml` : compile et exécute `ctest` (test de bout en bout : génération, compilation et exécution de `examples/`) à chaque push sur `main` et pour les pull requests.
- `.github/workflows/release.yml` (manuel, `workflow_dispatch`) : valide `VERSION`, compile, teste, crée un DEB et un tar.gz, pose le tag `vX.Y.Z` sur le commit compilé (échec si le tag pointe ailleurs) et crée une release GitHub dont les notes viennent de `git log`.
  Pour publier : incrémentez `VERSION`, fusionnez dans `main`, lancez le workflow.
