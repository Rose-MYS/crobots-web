#!/bin/bash
# Compare the WebAssembly engine (run in node) with the Linux build, frame by
# frame.  Both use the text display layer (tests/screen_log.c) and the same
# frozen clock, so the same random seed: every robot position, missile and
# damage value of every frame must be identical.
#
# Run from src/:  make web-test      (needs emcc, node, faketime)

cd "$(dirname "$0")/../src" || exit 1
NODEJS=build/web/crobots-node.js
CLOCK='2026-01-01 00:00:00'
# the frozen clock is read in this time zone (UTC+8, where the baseline was
# recorded), so the random seed is the same on any machine, e.g. GitHub's
export TZ=CST-8
SECS=$(faketime -f "$CLOCK" date +%s)
fail=0

frames() {	# keep the frame lines and the result line
    grep -a -E '^(INIT|FIELD|R |M |E |S |C |SCAN |FIRE )|winner is|draw' | tr -d '\r' | sed 's/^ *//'
}

linux() {
    printf '\n\n\n\n\n\n' | faketime -f "$CLOCK" ./crobots-log "$@" 2>&1 | frames
}

web() {		# web <cycles per step> robots...
    local step=$1; shift
    node ../tests/web-test.js "$NODEJS" "$SECS" "$step" "$@" 2>&1 | frames
}

check() {	# check <label> <cycles per step> robots...
    local label=$1 step=$2; shift 2
    local a b
    a=$(linux "$@")
    b=$(web "$step" "$@")
    if [ -n "$a" ] && [ "$a" = "$b" ]; then
        printf 'PASS  %-34s %6d frame lines, %s\n' "$label" "$(echo "$a" | wc -l)" "$(echo "$a" | tail -1)"
    else
        printf 'FAIL  %s\n' "$label"
        diff <(echo "$a") <(echo "$b") | head -10
        fail=1
    fi
}

check "2 robots, 30 cycles per step"   30   sniper.r counter.r
check "2 robots, 1 cycle per step"     1    sniper.r counter.r
check "4 robots, 30 cycles per step"   30   rabbit.r sniper.r rook.r counter.r
check "4 robots, 1000 cycles per step" 1000 rabbit.r sniper.r rook.r counter.r

# a compile error must not disturb the next robot (flex leftovers)
out=$(node ../tests/web-test.js "$NODEJS" "$SECS" 30 ../tests/badsyntax.r rabbit.r sniper.r 2>&1)
if echo "$out" | grep -q "badsyntax.r could not compile" &&
   echo "$out" | grep -q "rabbit.r compiled without errors" &&
   echo "$out" | grep -q "winner is\|draw"; then
    echo "PASS  compile error, then good robots"
else
    echo "FAIL  compile error, then good robots"; echo "$out" | tail -5; fail=1
fi

# a second battle without recompiling: must run and end normally
n=$(node ../tests/web-test.js "$NODEJS" "$SECS" 30 x2 sniper.r counter.r 2>&1 | grep -c "winner is\|draw")
if [ "$n" = 2 ]; then echo "PASS  two battles without recompiling"
else echo "FAIL  two battles without recompiling ($n results)"; fail=1; fi

[ $fail = 0 ] && echo "web-test: all passed" || echo "web-test: FAILED"
exit $fail
