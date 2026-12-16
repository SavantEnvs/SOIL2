#!/usr/bin/env bash
# mayhem/test.sh — runs what build.sh built, no compiling here:
#  1. upstream's four self-checking GL tests (src/test/test_DDS.cpp, test_HDR.cpp,
#     test_MobileCompressed.cpp, test_Grid.cpp). Each loads upstream's bin/ fixtures into a real GL
#     context (Mesa llvmpipe via SDL's offscreen driver) and exits 1 on any failure: the first three
#     read back format, size and pixels; test_Grid builds a texture array from
#     png_sprite_sheet.png (copied next to it by build.sh) in 5 flag cases and needs all 5 "[OK]".
#     They run from the repo root, where their default bin/ paths resolve. (The remaining
#     src/test programs, test_SOIL2.cpp and the generators, are interactive demos or fixture
#     generators with no pass/fail result.)
#  2. the known-answer self-test mayhem/soil2_selftest.c over the same fixtures: every image's
#     decoded size, channel count and pixel hash, and every texture loader's uploaded size, must
#     match mayhem/selftest.expected line for line.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"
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

runner="$SRC/mayhem/out/test/soil2_selftest"
expected="$SRC/mayhem/selftest.expected"
for b in "$runner" "$SRC"/mayhem/out/test/test_{DDS,HDR,MobileCompressed,Grid}; do
  if [ ! -x "$b" ]; then
    echo "test.sh: $b missing — run mayhem/build.sh first" >&2
    emit_ctrf soil2-selftest 0 1
    exit 1
  fi
done

passed=0; failed=0
# Upstream GL tests: software rendering, no display.
export SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1
for t in "test_DDS bin" "test_HDR bin/test_native_hdr.hdr" "test_MobileCompressed bin/mobile"; do
  set -- $t
  out=$("$SRC/mayhem/out/test/$1" "$2" 2>&1); rc=$?
  printf '%s\n' "$out"
  # every passing run ends with "... tests passed"; a skipped fixture would print "skipped"
  if [ "$rc" -eq 0 ] && grep -q 'tests passed$' <<<"$out" && ! grep -q skipped <<<"$out"; then
    passed=$((passed+1)); echo "PASS: $1"
  else
    failed=$((failed+1)); echo "FAIL: $1 (exit $rc)"
  fi
done
# test_Grid: exit 0 and all five flag cases report [OK]
out=$("$SRC/mayhem/out/test/test_Grid" 2>&1); rc=$?
printf '%s\n' "$out"
if [ "$rc" -eq 0 ] && [ "$(grep -c '^\[OK\]' <<<"$out")" -eq 5 ]; then
  passed=$((passed+1)); echo "PASS: test_Grid"
else
  failed=$((failed+1)); echo "FAIL: test_Grid (exit $rc)"
fi

files=()
while read -r name _; do files+=("$name"); done < <(awk '{print $1}' "$expected" | uniq)
# fixtures live in bin/ or bin/mobile/
actual=$(for f in "${files[@]}"; do
  if [ -f "bin/$f" ]; then p="bin/$f"; else p="bin/mobile/$f"; fi
  "$runner" "$p" 2>/dev/null
done)

while IFS= read -r line; do
  if grep -qxF -- "$line" <<<"$actual"; then passed=$((passed+1)); else failed=$((failed+1)); echo "FAIL: expected '$line'"; fi
done < "$expected"
emit_ctrf soil2-tests "$passed" "$failed"
