#!/usr/bin/env bash
#
# mayhem/test.sh — run upstream's GoogleTest suite (built by mayhem/build.sh) and report CTRF counts.
# The counts come from the gtest JSON report the binary itself writes: a binary that does not run
# its assertions writes no report and is counted as a failure.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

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

BIN="$SRC/build-tests/tests/tests"
if [ ! -x "$BIN" ]; then
  echo "test.sh: $BIN missing — mayhem/build.sh did not build the suite" >&2
  emit_ctrf gtest 0 1
  exit 1
fi

report="$(mktemp "${TMPDIR:-/tmp}/simpleini-gtest-XXXXXX.json")"
rm -f "$report"
# The suite reads tests.ini/example.ini/data/ relative to its own directory.
(cd "$SRC/build-tests/tests" && "$BIN" --gtest_output="json:$report")
rc=$?

if [ ! -s "$report" ]; then
  echo "test.sh: gtest wrote no report (rc=$rc)" >&2
  emit_ctrf gtest 0 1
  exit 1
fi

read -r total failures disabled < <(python3 -c '
import json,sys
d=json.load(open(sys.argv[1]))
print(d.get("tests",0), d.get("failures",0)+d.get("errors",0), d.get("disabled",0))' "$report")
rm -f "$report"
passed=$(( total - failures ))
[ "$rc" -eq 0 ] || [ "$failures" -gt 0 ] || failures=1
[ "$total" -gt 0 ] || failures=1
emit_ctrf gtest "$passed" "$failures" "$disabled"
