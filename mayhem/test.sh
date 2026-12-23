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

PLUTO="$SRC/out/pluto"
[ -x "$PLUTO" ] || { echo "missing $PLUTO: mayhem/build.sh should have produced it" >&2; emit_ctrf pluto 0 1 0; exit 1; }

passed=0; failed=0

# Known-answer tests: run a snippet and compare its stdout with the expected text.
ka() {
  local expected="$1" code="$2" got
  got=$("$PLUTO" -e "$code" 2>&1)
  if [ "$got" == "$expected" ]; then passed=$((passed+1)); else failed=$((failed+1)); echo "FAIL: $code => '$got' (want '$expected')" >&2; fi
}
ka 'aGVsbG8='                      'print(require"base64".encode("hello"))'
ka 'hello'                         'print(require"base64".decode("aGVsbG8="))'
ka '{"a":[1,2,3]}'                 'print(require"json".encode(require"json".decode([[{"a":[1,2,3]}]])))'
ka '3'                             'print(#require"json".decode("[1,2,3]"))'
ka '12345678901234567890123456791' 'print(tostring(require"bigint".new("12345678901234567890123456789") + require"bigint".new("2")))'
ka '1267650600228229401496703205376' 'print(tostring(require"bigint".pow(require"bigint".new(2), 100)))'
ka '5d41402abc4b2a76b9719d911017c592' 'print(require"crypto".md5("hello"))'
ka 'b'                             'print(("abc"):sub(2,2))'
ka '4'                             'switch 2 do case 2: print(4) break default: print(0) end'
ka 'true'                          'print(2 in {1,2,3})'
ka '120'                           'local function f(n) return n <= 1 and 1 or n * f(n-1) end print(f(5))'
ka 'hi 7'                          'local x = 7 print($"hi {x}")'
ka $'0\t1'                         'local a <const> = 0 print(a, 1)'
ka $'a\tx'                          'local x = require"xml".decode("<r><a>x</a></r>") print(x.children[1].tag, x.children[1].children[1])'

# Upstream's own suite is testes/_driver.pluto. It chdirs and runs each file with dofile; we run every file
# it runs as its own test (so one failure doesn't hide the rest), from a scratch copy of testes/ because some
# of them write files (the ffi test builds liblib.so). Each test asserts internally.
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
cp -r "$SRC/testes" "$WORK/testes"
ln -s "$SRC/src" "$WORK/src"   # lib.cpp of the ffi test includes ../../../src/vendor/Soup
cd "$WORK/testes"
run() {  # run <name> <expected-exit-ok:0|1> <pluto args...>   (1 = the file must be rejected, as _driver asserts)
  local name="$1" want="$2" out rc; shift 2
  out=$(timeout 900 "$PLUTO" "$@" 2>&1); rc=$?
  if { [ "$want" = 0 ] && [ $rc -eq 0 ]; } || { [ "$want" = 1 ] && [ $rc -eq 1 ]; }; then passed=$((passed+1)); else failed=$((failed+1)); echo "FAIL: $name (rc=$rc)" >&2; echo "$out" | tail -5 >&2; fi
}
# basic.pluto's socket tests connect to "localhost" and "::1" over UDP; the build containers have no IPv6
# loopback (localhost resolves to ::1 first and the connect fails), so those two clients use 127.0.0.1 instead.
# Every other line of basic.pluto runs unmodified.
sed -e 's/"::1"/"127.0.0.1"/' -e 's/connect("localhost"/connect("127.0.0.1"/' pluto/basic.pluto > pluto/basic-ipv4.pluto
run pluto/basic.pluto 0 -W pluto/basic-ipv4.pluto
for f in preprocessor include test_compilation_errors error_messages warning_messages; do run "pluto/$f" 0 "pluto/$f.pluto"; done
# _driver.pluto: assert(dofile("many-consts") == "Hello255"); assert(pcall(dofile, "many-locals") == false)
run pluto/many-consts 0 -e 'assert(dofile("pluto/many-consts.pluto") == "Hello255")'
run pluto/many-locals 1 pluto/many-locals.pluto   # must fail to compile: too many registers (limit is 255)
# ffi test compiles lib.cpp with `clang` (present in the build image) and loads it
if command -v clang >/dev/null; then run pluto/ffi 0 -e 'io.currentdir("pluto/ffi") dofile("test.pluto")'
else failed=$((failed+1)); echo "FAIL: pluto/ffi: clang not found" >&2; fi
for f in strings tpack literals locals constructs math sort nextvar vararg closure goto bitwise utf8 events pm calls errors \
         gc db coroutine gengc verybig; do
  run "$f.lua" 0 -W "$f.lua"
done
# _driver.pluto runs big.lua as a coroutine body (it yields): it must yield 'b' then 'a'
run big.lua 0 -W -e 'local f = coroutine.wrap(assert(loadfile("big.lua"))) assert(f() == "b") assert(f() == "a")'

emit_ctrf pluto-testes "$passed" "$failed" 0
