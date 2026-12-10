#!/usr/bin/env bash
#
# mayhem/build.sh — build simpleini's fuzz harnesses and its GoogleTest suite.
# simpleini is header-only (SimpleIni.h), so "building the project with the sanitizers" means
# compiling each harness TU (which instantiates the whole library) with $SANITIZER_FLAGS.
# Outputs: build-fuzz/<target> + build-fuzz/<target>-standalone, build-tests/tests/tests.
# Both build dirs match upstream's `build*/` .gitignore pattern, so `git clean -ffdX` removes them.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

: "${SRC:=/mayhem}"
cd "$SRC"

OUT="$SRC/build-fuzz"
mkdir -p "$OUT"

# 1+2) Harnesses (each instantiates the header-only library, so the library is instrumented too).
CXXFLAGS_FUZZ="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -std=c++17 -I$SRC -I$SRC/mayhem/harnesses"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

for t in fuzz_load_a fuzz_load_w fuzz_incremental fuzz_stream; do
  # Fuzzer: compile + link with $LIB_FUZZING_ENGINE so SanCov instruments the harness and library.
  $CXX $CXXFLAGS_FUZZ $LIB_FUZZING_ENGINE "$SRC/mayhem/harnesses/$t.cpp" "$OUT/lsan_off.o" -o "$OUT/$t"
  # Standalone reproducer: same TU, run-once driver, no libFuzzer runtime.
  $CXX $CXXFLAGS_FUZZ "$SRC/mayhem/harnesses/$t.cpp" "$OUT/standalone_main.o" "$OUT/lsan_off.o" -o "$OUT/$t-standalone"
done

# 3) Upstream's GoogleTest suite with its NORMAL flags, against the system GoogleTest (offline).
cmake -S "$SRC" -B "$SRC/build-tests" -DCMAKE_BUILD_TYPE=Debug -DSIMPLEINI_USE_SYSTEM_GTEST=ON \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" -DCMAKE_C_FLAGS="$COVERAGE_FLAGS"
cmake --build "$SRC/build-tests" -j"$MAYHEM_JOBS" --target tests
