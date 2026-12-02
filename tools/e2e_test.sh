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
