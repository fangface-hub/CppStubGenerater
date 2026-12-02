[English](README.md) | 日本語 | [Deutsch](README_de.md) | [Français](README_fr.md) | [Italiano](README_it.md) | [한국어](README_ko.md) | [简体中文](README_zh.md)

# CppStubGenerater
[cpp_unittest_tips](https://github.com/fangface-hub/cpp_unittest_tips) のスタブ設計手法に対応する C++ 単体テスト用スタブジェネレーターです。

- C++17 で記述
- Clang LibTooling でコードを解析し、`--` 以降のコンパイラオプションをそのまま渡します
- 出力は [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) による Jinja2 テンプレートで描画します

## ビルド

```sh
sudo apt install libclang-dev llvm-dev clang cmake g++
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

(CMake が LLVM/Clang を見つけられない場合は `-DLLVM_DIR=... -DClang_DIR=...` を追加してください。)

## 使い方

```sh
build/cppstubgen --class=SUT --output-dir=out src/SUT.h -- -std=c++17 -Isrc
```

マニュアル: `man cppstubgen`(`docs/man1/cppstubgen.1`、翻訳は `docs/<lang>/man1/`)。

`--` 以降は Clang にそのまま渡されます(`compile_commands.json` がある場合は `-p <ビルドディレクトリ>` も使えます)。
生成物は `SUTStub.h` / `SUTStub.cpp` / `SUTReal.cpp`(変更していない SUT 実装を `virtual` 注入付きでコンパイルするファイル)です。
`SUTStub` は `SUT` を継承し、protected/private を含む各メソッドを実物とスタブで切り替えられます(`SetUseReal`、`SetStubReturn`)。`examples/` を参照してください。

| オプション | 既定値 | 意味 |
|---|---|---|
| `--class` | (`--class` と `--function` のどちらか必須) | スタブ化するクラス |
| `--function` | | スタブ化する自由関数(全オーバーロード、修飾名または非修飾名) |
| `--output-dir` | `.` | 出力ディレクトリ |
| `--template-dir` | インストール済みテンプレート、なければ `templates/` | テンプレートディレクトリ |
| `--header-template`, `--source-template` | `stub_header.h.j2`, `stub_source.cpp.j2` | テンプレート名 |
| `--suffix` | `Stub` | スタブクラス名の接尾辞 |
| `--header-ext`, `--source-ext` | `.h`, `.cpp` | 出力ファイルの拡張子 |
| `--real-template` | `stub_real.cpp.j2` | SUTReal のテンプレート名 |
| `--sut-source` | SUT ヘッダーの拡張子を `.cpp` にしたもの | 実装を `#include` する名前 |
| `--sut-header` | クラスを宣言しているファイル | `#include` に使う名前 |

テンプレート変数: `class_name`, `qualified_class`, `stub_class`, `stub_header`, `sut_header`,
`virtual_names`, `slot_types`, `extra_includes`, `methods`(`id`, `name`, `ret`, `params`, `args`, `slot_index`,
`quals`, `slot_type`, `is_void`)。

制限: static・テンプレート・演算子・final・純粋仮想以外のメソッド(public、protected、private)が対象です。アクセスはテストビルドで `#define private public` により開放します。

名前空間: 名前空間内のクラスに対応しています(`--class=ns::Foo` または `--class=Foo`)。スタブクラスはグローバル名前空間に生成され、ヘッダ末尾の `#define Foo FooStub` により、include 以降の `Foo` というトークンはすべて置き換わります(別の名前空間の同名クラスも含みます)。

自由関数: `--function=util::Read` で `ReadStub.h` / `ReadStub.cpp` を生成します(`Real` ファイルはありません)。全オーバーロードの `ReadStub` が元の関数と同じ名前空間に宣言され、ヘッダ末尾の `#define Read ReadStub` により、`--include ReadStub.h` でコンパイルしたコードからの呼び出しがスタブに向きます。戻り値は `util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, v)` で設定し(オーバーロードごとに `Call`、`Call_1`、…)、`Reset()` で解除します。元の関数は呼び出されません。static・テンプレート・可変長引数・演算子・無名名前空間の関数は対象外です。クラスと同じトークン置換の注意が当てはまります。`examples/` を参照してください。

## 依存関係とライセンス

本プロジェクトのライセンスは `LICENSE` を参照してください。依存物のライセンス文は `third_party_licenses/` にあります。

| 依存物 | バージョン | ライセンス | `cppstubgen` へのリンク | ライセンスファイル |
|---|---|---|---|---|
| [LLVM / Clang](https://llvm.org)(LibTooling、`libclang-cpp`、`libLLVM`) | 18.x(システムパッケージ) | Apache-2.0 with LLVM Exceptions | あり(動的) | `LLVM-Clang-LICENSE.TXT` |
| [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp)(git submodule) | `third_party/Jinja2Cpp` (1095a70b) | MPL-2.0 | あり(静的) | `Jinja2Cpp-LICENSE-MPL-2.0.txt` |
| ↳ [fmt](https://github.com/fmtlib/fmt)(Jinja2Cpp が取得) | 12.2.0 | MIT | あり | `fmt-LICENSE.txt` |
| ↳ [expected-lite](https://github.com/nonstd-lite/expected-lite)(取得) | 0.10.0 | BSL-1.0 | あり | `expected-lite-LICENSE.txt` |
| ↳ [fast_float](https://github.com/fastfloat/fast_float)(取得) | 8.2.10 | MIT OR Apache-2.0 OR BSL-1.0(MIT を選択) | あり | `fast_float-LICENSE-MIT.txt` |
| ↳ unordered_dense、lexertk、value-types、Unicode データ(Jinja2Cpp に同梱) | 通知を参照 | MIT / Unicode | あり | `Jinja2Cpp-THIRD-PARTY-NOTICES.txt` |

ビルドツール(CMake、g++)は `cppstubgen` に同梱されません。

## CI/CD とバージョン管理

- `VERSION` に `X.Y.Z` 形式のバージョンを 1 つだけ記載します(`cppstubgen --version` にも反映)。
- `.github/workflows/ci.yml`: `main` への push と PR で、ビルドと `ctest`(`examples/` に対する生成・コンパイル・実行のエンドツーエンドテスト)を実行します。
- `.github/workflows/release.yml`(手動 `workflow_dispatch`): `VERSION` の検証、ビルド、テスト、DEB と tar.gz の作成を行い、ビルドしたコミットに `vX.Y.Z` タグを付け(別のコミットを指す既存タグがあれば失敗)、`git log` から変更履歴を作って GitHub Release を作成します。
  リリース手順: `VERSION` を更新し、`main` にマージして、ワークフローを実行します。
