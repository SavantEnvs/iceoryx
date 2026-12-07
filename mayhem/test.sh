#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's googletest binaries, run as upstream CI runs them: tools/ci/build-test-ubuntu.sh ->
# tools/run_tests.sh all -> the `all_tests` target of iceoryx_meta/tests.cmake, i.e. every
# {platform,hoofs,posh,binding_c} module and integration test binary plus hoofs_mocktests, each with
# upstream's own --gtest_filter=-*.TimingTest_* (the timing tests are a separate upstream target).
# build.sh built them with normal flags under build/tests. Nothing else is excluded: the tests that
# need the extra users from tools/scripts/add_test_users.sh (no sudo in the image) or ACL support
# skip themselves with GTEST_SKIP, and the CTRF report counts them as skipped.
UPSTREAM_FILTER='-*.TimingTest_*'
passed=0 failed=0 skipped=0
run_suite() {  # run_suite <binary name>
  local bin out p f s
  bin=$(find "$SRC/build/tests" -type f -name "$1" -perm -u+x -print -quit)
  if [ -z "$bin" ]; then echo "test runner $1 missing — build.sh should have built it" >&2; failed=$((failed+1)); return; fi
  out=$(cd "$(dirname "$bin")" && "$bin" --gtest_filter="$UPSTREAM_FILTER" 2>&1); echo "$out" | tail -n 30
  p=$(echo "$out" | sed -n 's/^\[  PASSED  \] \([0-9]*\) test.*/\1/p' | tail -1)
  f=$(echo "$out" | sed -n 's/^\[  FAILED  \] \([0-9]*\) test.*/\1/p' | tail -1)
  s=$(echo "$out" | sed -n 's/^\[  SKIPPED \] \([0-9]*\) test.*/\1/p' | tail -1)
  # No gtest summary at all (runner neutered / crashed before reporting) counts as a failure.
  if [ -z "$p" ] && [ -z "$f" ]; then echo "no gtest summary from $1" >&2; failed=$((failed+1)); return; fi
  echo "== $1: passed=${p:-0} failed=${f:-0} skipped=${s:-0}"
  passed=$((passed + ${p:-0})); failed=$((failed + ${f:-0})); skipped=$((skipped + ${s:-0}))
}
# Same order as all_tests: module tests, mock tests, integration tests.
for t in platform_moduletests hoofs_moduletests posh_moduletests binding_c_moduletests hoofs_mocktests \
         platform_integrationtests hoofs_integrationtests posh_integrationtests binding_c_integrationtests; do
  run_suite "$t"
done
emit_ctrf "gtest" "$passed" "$failed" "$skipped"
