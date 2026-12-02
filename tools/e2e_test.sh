#!/usr/bin/env bash
# Usage: e2e_test.sh <cppstubgen> <source root>
# Generates the stub for examples/, builds it with the real SUT and runs the example test.
set -euo pipefail
cppstubgen=$(realpath "$1")
root=$(realpath "$2")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

"$cppstubgen" --class=SUT --output-dir="$out" "$root/examples/src/SUT.h" -- -std=c++17 -I"$root/examples/src"
cxx=${CXX:-g++}
flags=(-std=c++17 -I"$root/examples/src" -I"$out")
"$cxx" "${flags[@]}" -include SUTStub.h -c "$root/examples/test/test_sut.cpp" -o "$out/t.o"
"$cxx" "${flags[@]}" -c "$out/SUTStub.cpp" -o "$out/s.o"
"$cxx" "${flags[@]}" -c "$out/SUTReal.cpp" -o "$out/r.o"
"$cxx" "$out/t.o" "$out/s.o" "$out/r.o" -o "$out/test"
"$out/test"

# Header-only class: no implementation file exists, so the Real wrapper includes only the header.
out2="$out/header_only"
mkdir -p "$out2"
"$cppstubgen" --class=HeaderOnly --output-dir="$out2" "$root/examples/src/HeaderOnly.h" -- -std=c++17 -I"$root/examples/src"
! grep -q '#include ".*\.cpp"' "$out2/HeaderOnlyReal.cpp"
flags=(-std=c++17 -I"$root/examples/src" -I"$out2")
"$cxx" "${flags[@]}" -include HeaderOnlyStub.h -c "$root/examples/test/test_header_only.cpp" -o "$out2/t.o"
"$cxx" "${flags[@]}" -c "$out2/HeaderOnlyStub.cpp" -o "$out2/s.o"
"$cxx" "${flags[@]}" -c "$out2/HeaderOnlyReal.cpp" -o "$out2/r.o"
"$cxx" "$out2/t.o" "$out2/s.o" "$out2/r.o" -o "$out2/test"
"$out2/test"

# Free function: every overload of util::Read is replaced by util::ReadStub through a macro.
out3="$out/function"
mkdir -p "$out3"
"$cppstubgen" --function=util::Read --output-dir="$out3" "$root/examples/src/Util.h" -- -std=c++17 -I"$root/examples/src"
flags=(-std=c++17 -I"$root/examples/src" -I"$out3")
"$cxx" "${flags[@]}" -include ReadStub.h -c "$root/examples/src/Twice.cpp" -o "$out3/sut.o"
"$cxx" "${flags[@]}" -include ReadStub.h -c "$root/examples/test/test_function.cpp" -o "$out3/t.o"
"$cxx" "${flags[@]}" -c "$out3/ReadStub.cpp" -o "$out3/s.o"
"$cxx" "$out3/sut.o" "$out3/t.o" "$out3/s.o" -o "$out3/test"
"$out3/test"
