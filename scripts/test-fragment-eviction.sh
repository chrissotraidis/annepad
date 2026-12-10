#!/usr/bin/env bash

set -euo pipefail
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
source "$script_dir/lib/common.sh"

runtime="$ANNEPAD_SOURCES/N64ModernRuntime"
overlays_cpp="$runtime/librecomp/src/overlays.cpp"
[[ -f "$overlays_cpp" ]] || die "N64ModernRuntime overlays.cpp is missing; run scripts/fetch-sources.sh first"

build_dir="$ANNEPAD_ROOT/build-tests/fragment-eviction"
cmake -E make_directory "$build_dir"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable \
    -DN64MODERN_NO_DYNAMIC_CODE=1 \
    -DANNEPAD_RELEASE_BUILD=1 \
    -I"$runtime/librecomp/include" \
    -I"$runtime/librecomp/include/librecomp" \
    -I"$runtime/librecomp/src" \
    -I"$runtime/ultramodern/include" \
    -I"$runtime/N64Recomp/include" \
    -I"$runtime/thirdparty" \
    -I"$runtime/thirdparty/concurrentqueue" \
    -I"$runtime/thirdparty/o1heap" \
    "$overlays_cpp" \
    "$ANNEPAD_ROOT/tests/fragment_eviction_test.cpp" \
    -o "$build_dir/fragment_eviction_test"
(cd "$build_dir" && "$build_dir/fragment_eviction_test")

note "Multi-instance fragment eviction and data-context resolution regression passed."
