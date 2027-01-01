#!/bin/bash
# run_tests.sh - the Dale regression gate (ROADMAP Phase 0, item 6)
#
# Does a clean build, runs every maintained test suite in tests/, and
# diffs each run's output against its golden file in tests/expected/.
# Exit codes are checked too.
#
# Special cases encoded here (this is the whole point of the gate - do
# not run these suites by hand with different flags):
#   - SafeViolatePast.d / SafeViolateFront.d set safe mode in code and
#     must halt with exit 1.
#   - SafeViolateIndex.d runs WITH -safe (the command-line flag is what
#     triggers its violation); exit 1.
#   - SafeModeTest.d runs WITHOUT -safe (its test 1 pins dangerous as
#     the default mode).
#   - basedefs.d is an include file, not a suite - never run directly.
#   - The 1984-era scratch .d files (hello, linear, minimal, ...) are
#     not part of the gate; they are listed in SCRATCH below.
#   - SimpleTest.d's golden has been clean since the instance-variable
#     change (manual 2.A.3, Dec 2026): its old "unbound symbol result" /
#     "unbound symbol value" / "illegal assignment must be a lval"
#     diagnostics in tests 1 and 10 are gone — the ivar assignments
#     evaluate now. No special case remains.
#
# Usage:
#   ./run_tests.sh            run the gate; exit 0 iff everything matches
#   ./run_tests.sh --update   regenerate goldens from the current build
#                             (after an INTENDED behavior change; review
#                             the golden diff before committing it)
#
# Determinism: the interpreter's debug printfs print raw pointer values
# (expression(0x..), block(0x..), MkInstance(0x..), [%p]) which ASLR
# changes on every run.  Both capture and compare normalize every
# 0x<hex> token to 0xADDR, so goldens are stable.  Every value the
# language itself prints (integers, booleans, strings, reals) is
# decimal, exponent or plain text and can never match the 0x pattern.  All pointer-printing
# formats in the sources carry an explicit 0x or use %p - verified
# against the code before this rule was chosen.

set -u
LC_ALL=C
export LC_ALL

ROOT="$(cd "$(dirname "$0")" && pwd)"
CODE="$ROOT/code"
EXP="$ROOT/tests/expected"
DALE="$CODE/dale"

# name|dale-args|expected-exit     (suite file is tests/<name>.d)
SUITES=(
"SimpleTest||0"
"ControlFlowTest||0"
"NaryTest||0"
"ReturnTest||0"
"IncludeTest||0"
"CommentTest||0"
"StampTest||0"
"DumpTest||0"
"PrecedenceTest||0"
"fulltest||0"
"MemoryTest||0"
"ArrayTest||0"
"SafeModeTest||0"
"SafeViolatePast||1"
"SafeViolateFront||1"
"SafeViolateIndex|-safe|1"
"BraceTest||0"
"InstanceTest||0"
"InstanceDeathTest||0"
"FloatTest||0"
"CStyleTest||0"
)

# 1984-era scratch programs - in tests/ but not part of the gate
SCRATCH="hello linear minimal minimal_test prims test test1 test2 test3 tmptest"

UPDATE=0
[ "${1:-}" = "--update" ] && UPDATE=1

mkdir -p "$EXP"

# ---- build (clean: a gate must not test a stale binary) ----------------
BLOG="$(mktemp)"
if ! (cd "$CODE" && make clean >/dev/null && make) >"$BLOG" 2>&1; then
        echo "BUILD FAILED:"
        cat "$BLOG"
        rm -f "$BLOG"
        exit 2
fi
rm -f "$BLOG"
if [ ! -x "$DALE" ]; then
        echo "no dale binary after build"
        exit 2
fi

normalize() {
        sed -e 's/0x[0-9a-fA-F][0-9a-fA-F]*/0xADDR/g' "$1"
}

npass=0
nfail=0
nall=0
failed=""

for entry in "${SUITES[@]}"; do
        name="${entry%%|*}"
        rest="${entry#*|}"
        args="${rest%%|*}"
        want="${rest##*|}"
        src="$ROOT/tests/$name.d"
        nall=$((nall+1))
        if [ ! -f "$src" ]; then
                echo "FAIL $name: missing $src"
                nfail=$((nfail+1)); failed="$failed $name"
                continue
        fi
        out="$(mktemp)"
        norm="$(mktemp)"
        (cd "$CODE" && ./dale $args "../tests/$name.d") >"$out" 2>&1
        got=$?
        normalize "$out" >"$norm"
        rm -f "$out"
        ok=1
        if [ "$got" -ne "$want" ]; then
                echo "FAIL $name: exit $got, expected $want"
                ok=0
        fi
        if [ "$UPDATE" -eq 1 ]; then
                cp "$norm" "$EXP/$name.out"
                echo "golden written: $name.out (exit $got)"
        elif [ ! -f "$EXP/$name.out" ]; then
                echo "FAIL $name: no golden tests/expected/$name.out"
                echo "       (run ./run_tests.sh --update to create it)"
                ok=0
        elif ! diff -q "$EXP/$name.out" "$norm" >/dev/null; then
                echo "FAIL $name: output differs from golden:"
                diff -u "$EXP/$name.out" "$norm" | head -30
                ok=0
        fi
        rm -f "$norm"
        if [ "$ok" -eq 1 ]; then
                echo "PASS $name (exit $got)"
                npass=$((npass+1))
        else
                nfail=$((nfail+1)); failed="$failed $name"
        fi
done

# reminder: any .d file in tests/ that the matrix does not cover
covered=" $(printf '%s\n' "${SUITES[@]}" | cut -d'|' -f1 | tr '\n' ' ') "
for f in "$ROOT"/tests/*.d; do
        n="$(basename "$f" .d)"
        [ "$n" = "basedefs" ] && continue
        case " $SCRATCH " in *" $n "*) continue;; esac
        case "$covered" in *" $n "*) ;; *)
                echo "(not gated: tests/$n.d - add it to SUITES or SCRATCH)"
                ;; esac
done

echo "----------------------------------------"
if [ "$nfail" -eq 0 ]; then
        echo "ALL $npass/$nall SUITES MATCH EXPECTED OUTPUT"
        exit 0
else
        echo "$nfail/$nall SUITES FAILED:$failed"
        exit 1
fi
