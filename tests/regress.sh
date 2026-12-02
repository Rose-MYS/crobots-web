#!/bin/bash
# Regression test: the game must behave exactly the same after code changes.
#
#   tests/regress.sh record   build, run, save output as tests/baseline.txt
#   tests/regress.sh          build, run, compare with tests/baseline.txt
#   NOBUILD=1 tests/regress.sh   compare without rebuilding
#
# What is compared
# - the compiler listing (generated robot machine code) of every sample robot
# - match results with a frozen clock (faketime -f: the clock does not move,
#   so a slow start cannot shift the random seed by a second)
# - 32-bit robot arithmetic: tests/int32.r traced in debug mode
# - play (screen) mode through the text display layer (crobots-log), and the
#   same battles run in steps of 1 and 1000 rounds, which must not change them
#
# Needs: make, gcc, bison, flex, ncurses, faketime  (Linux / WSL)

# the frozen clock is read in this time zone (UTC+8, where the baseline was
# recorded), so the random seed is the same on any machine, e.g. GitHub's
export TZ=CST-8

set -u
cd "$(dirname "$0")/../src" || exit 2
BASE=../tests/baseline.txt
OUT=$(mktemp)

# NOBUILD=1 tests the ./crobots already built (e.g. with another compiler)
if [ -z "${NOBUILD:-}" ]; then
    make -s >/dev/null 2>&1 || { echo "BUILD FAILED"; exit 2; }
fi

run() {   # run crobots with a frozen clock; Enter answers the "press enter" prompts
    printf '\n\n\n\n\n\n' | faketime -f '2026-01-01 00:00:00' ./crobots "$@" 2>&1 | relative
}

# The compiler listing prints instruction memory addresses, which change on
# every run (address randomization) and with code size.  Replace each address
# (a number with 9+ digits) by its offset from the first address of the run.
relative() {
    awk '{
        line = $0; out = ""
        while (match(line, /[0-9]{9,}/)) {
            n = substr(line, RSTART, RLENGTH) + 0
            if (base == "") base = n
            out = out substr(line, 1, RSTART - 1) "@" (n - base)
            line = substr(line, RSTART + RLENGTH)
        }
        print out line
    }'
}

{
    for r in rabbit.r sniper.r rook.r counter.r target.r; do
        echo "===== compile $r"
        run -c "$r"
    done
    echo "===== compile error, then a good robot (nothing left over)"
    run -c ../tests/badsyntax.r rabbit.r | grep -a "could not compile\|compiled without\|Error"
    echo "===== match rabbit sniper"
    run -m3 rabbit.r sniper.r
    echo "===== match rook counter"
    run -m3 rook.r counter.r
    echo "===== match all four"
    run -m3 rabbit.r sniper.r rook.r counter.r
    echo "===== match short cycle limit"
    run -m2 -l20000 sniper.r counter.r
    echo "===== 32-bit robot arithmetic (tests/int32.r, debug trace)"
    { printf '

'; for i in $(seq 1 400); do echo; done; echo q; }         | ./crobots -d ../tests/int32.r 2>&1 | grep -a "binary operation"
} > "$OUT"

playlog() {   # $1 = binary; two battles, frozen clock
    for battle in "rook.r sniper.r counter.r rabbit.r" "sniper.r counter.r"; do
        printf '\n\n\n\n\n\n' | faketime -f '2026-01-01 00:00:00' "$1" $battle 2>&1
    done
}
{
    echo "===== play mode, text display layer"
    make -s crobots-log >/dev/null 2>&1 || echo "crobots-log BUILD FAILED"
    playlog ./crobots-log > /tmp/regress_play.log
    echo "lines: $(wc -l < /tmp/regress_play.log)  md5: $(md5sum < /tmp/regress_play.log | cut -c1-32)"
    grep -a -o "And the winner is: ([0-9]) [a-z.]*\|It's a draw" /tmp/regress_play.log
    echo "===== play mode in steps of 1 and 1000 rounds (same battles)"
    for st in 1 1000; do
        make -s B=build-s$st CFLAGS="-O2 -DUNIX -DPLAY_STEP=$st" crobots-log >/dev/null 2>&1 \
            || echo "step $st BUILD FAILED"
        if playlog ./crobots-log | cmp -s - /tmp/regress_play.log; then
            echo "step $st: same"
        else
            echo "step $st: DIFFERENT"
        fi
        rm -rf build-s$st crobots-log
    done
    rm -f /tmp/regress_play.log
} >> "$OUT"

trace=$( { printf '\n%.0s' {1..800}; echo q; } | ./crobots -d ../tests/cppstyle.r 2>&1 | grep -a '^drive:')
if [ "$trace" != $'drive: degree 5, speed 1\ndrive: degree 17, speed 6' ]; then
    printf 'FAIL: v3 initialization and loop trace:\n%s\n' "$trace"; exit 1
fi
errors=$(run -c ../tests/global-init.r ../tests/cppstyle.r)
if ! grep -Fq 'global variables start at zero' <<< "$errors" ||
   ! grep -Fq 'global-init.r could not compile' <<< "$errors" ||
   ! grep -Fq 'cppstyle.r compiled without errors' <<< "$errors" ||
   grep -Fq 'undeclared variables' <<< "$errors"; then
    echo 'FAIL: global initializer diagnostic or following compile'; exit 1
fi
echo 'PASS: v3 initializers, booleans, nested and zero-trip loops, global initializer rejection'

trace=$( { printf '\n%.0s' {1..800}; echo q; } | ./crobots -d ../tests/loop-break.r 2>&1 | grep -a '^drive:')
if [ "$trace" != $'drive: degree 10, speed 2\ndrive: degree 20, speed 3\ndrive: degree 30, speed 5' ]; then
    printf 'FAIL: break execution trace:\n%s\n' "$trace"; exit 1
fi
errors=$(run -c ../tests/bad-break.r ../tests/loop-break.r)
if ! grep -Fq "'break' outside a loop" <<< "$errors" ||
   ! grep -Fq 'bad-break.r could not compile' <<< "$errors" ||
   ! grep -Fq 'loop-break.r compiled without errors' <<< "$errors"; then
    echo 'FAIL: out-of-loop break diagnostic or following compile'; exit 1
fi
echo 'PASS: while, for and nested break traces; out-of-loop break rejected'

if [ "${1:-}" = record ]; then
    mv "$OUT" "$BASE"
    echo "baseline recorded: $(wc -l < "$BASE") lines"
    exit 0
fi

if diff -u "$BASE" "$OUT" > "$OUT.diff"; then
    echo "PASS: output identical to baseline ($(wc -l < "$BASE") lines)"
    rm -f "$OUT" "$OUT.diff"
    exit 0
else
    echo "FAIL: output differs from baseline (first 40 diff lines):"
    head -40 "$OUT.diff"
    # keep the evidence: full diff and full output, for later diagnosis
    cp "$OUT.diff" /tmp/crobots-regress-fail.diff
    cp "$OUT" /tmp/crobots-regress-fail.out
    echo "full diff kept in /tmp/crobots-regress-fail.diff"
    rm -f "$OUT" "$OUT.diff"
    exit 1
fi
