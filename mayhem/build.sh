#!/usr/bin/env bash
# mayhem/build.sh — build iceoryx (sanitized), its fuzz harnesses, and the upstream module tests.
# Runs in the commit image as `mayhem` in /mayhem; re-runnable and offline (cpptoml comes from
# /opt/toolchains/deps, googletest from apt).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

CPPTOML_DIR=/opt/toolchains/deps/cpptoml-0.1.1/lib/cmake/cpptoml
# (posh's module tests include <cpptoml.h> directly, so the test build also gets its include dir.)
GTEST_DIR=$(dirname "$(find /usr/lib /usr/share -name GTestConfig.cmake -print -quit)")
COMMON_OPTS=(-DCCACHE=OFF -DDOWNLOAD_TOML_LIB=OFF -Dcpptoml_DIR="$CPPTOML_DIR"
             -DIOX_REPRODUCIBLE_BUILD=ON)

# Coverage instrumentation for the library itself, so the fuzzer sees edges in iceoryx, not only in
# the harness; dropped together with the sanitizers when SANITIZER_FLAGS is explicitly empty.
FUZZ_CFLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS"
case "$LIB_FUZZING_ENGINE" in *-fsanitize=fuzzer*) FUZZ_CFLAGS="$FUZZ_CFLAGS -fsanitize=fuzzer-no-link" ;; esac

# 1) iceoryx itself, sanitized + DWARF 3, installed into a private prefix.
cmake -S iceoryx_meta -B build/fuzz "${COMMON_OPTS[@]}" -DBINDING_C=OFF -DCMAKE_BUILD_TYPE= \
      -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS" \
      -DCMAKE_INSTALL_PREFIX="$SRC/build/fuzz/install"
cmake --build build/fuzz -j"$MAYHEM_JOBS"
cmake --install build/fuzz >/dev/null

# 2) The harnesses (each twice: libFuzzer + standalone run-once reproducer), each linking
#    mayhem/lsan_off.cc (LeakSanitizer off at build time, SPEC §6.2 item 15). The harness TUs get
#    FUZZ_CFLAGS too: they instantiate iceoryx's header templates (iox::string insert/substr,
#    Serialization, convert), and those bodies only give the fuzzer edges if SanCov instruments them.
cmake -S mayhem/harnesses -B build/harnesses -DCMAKE_BUILD_TYPE= \
      -DCMAKE_PREFIX_PATH="$SRC/build/fuzz/install" -Dcpptoml_DIR="$CPPTOML_DIR" \
      -DCMAKE_C_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS" \
      -DLIB_FUZZING_ENGINE="$LIB_FUZZING_ENGINE" -DSTANDALONE_FUZZ_MAIN="$STANDALONE_FUZZ_MAIN" \
      -DLSAN_OFF="$SRC/mayhem/lsan_off.cc"
cmake --build build/harnesses -j"$MAYHEM_JOBS"
for h in fuzz_roudi_config_toml fuzz_gateway_config_toml fuzz_ipc_message fuzz_serialization \
         fuzz_string fuzz_cli_parser fuzz_roudi_cmdline; do
  install -m 755 "build/harnesses/$h" "/mayhem/$h"
  install -m 755 "build/harnesses/$h-standalone" "/mayhem/$h-standalone"
done

# 3) Upstream's test binaries, NORMAL flags, for mayhem/test.sh: every binary of upstream's
#    `all_tests` target (iceoryx_meta/tests.cmake, run by CI's tools/run_tests.sh all) — the
#    platform/hoofs/posh/binding_c module and integration tests plus hoofs' mock tests. BINDING_C is
#    on here (only here) so the C binding's tests are built too.
TEST_BINS=(platform_moduletests hoofs_moduletests posh_moduletests binding_c_moduletests hoofs_mocktests
           platform_integrationtests hoofs_integrationtests posh_integrationtests binding_c_integrationtests)
cmake -S iceoryx_meta -B build/tests "${COMMON_OPTS[@]}" -DBINDING_C=ON -DCMAKE_BUILD_TYPE=Release -DBUILD_TEST=ON \
      -DGTest_DIR="$GTEST_DIR" -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" \
      -DCMAKE_CXX_FLAGS="-isystem /opt/toolchains/deps/cpptoml-0.1.1/include $COVERAGE_FLAGS"
cmake --build build/tests -j"$MAYHEM_JOBS" --target "${TEST_BINS[@]}"
