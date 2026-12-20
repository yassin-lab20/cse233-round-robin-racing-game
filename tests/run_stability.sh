#!/usr/bin/env bash
#
# CSE233 Operating Systems - Round-Robin Racing Game
# Stability run: repeated races with every extension enabled, across the
# normal build, the ThreadSanitizer build and the AddressSanitizer build.
#
# Usage: ./tests/run_stability.sh     (also: make stability, or make test)
# Writes tests/logs/15_stability.log. Exit status is 0 only if every run was
# clean: exit status 0, no sanitizer or invariant diagnostic, the race reached
# the finish line and the invariant checker reported no failure.

set -u

cd "$(dirname "$0")/.." || exit 1

LOG=tests/logs
WORK=$LOG/stability
OUT=$LOG/15_stability.log

NORMAL=20
TSAN=10
ASAN=10
TIMEOUT=120

OPTIONS="-n 6 -l 150 -q 30 -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000"

mkdir -p "$WORK"

failures=0
failed_runs=""
build_notes=""

note_failure() {
    failures=$((failures + 1))
    failed_runs="$failed_runs
  FAIL $1"
}

# one_run <label> <binary> <seed> <environment assignment, may be empty>
one_run() {
    local label=$1 bin=$2 seed=$3 assign=${4:-}
    local log=$WORK/$label.log
    local status

    if [ -n "$assign" ]; then
        env "$assign" timeout "$TIMEOUT" "$bin" $OPTIONS -S "$seed" >"$log" 2>&1
        status=$?
        if [ "$status" -eq 66 ] && grep -q 'unexpected memory mapping' "$log" && command -v setarch >/dev/null 2>&1; then
            env "$assign" timeout "$TIMEOUT" setarch "$(uname -m)" -R "$bin" $OPTIONS -S "$seed" >"$log" 2>&1
            status=$?
        fi
    else
        timeout "$TIMEOUT" "$bin" $OPTIONS -S "$seed" >"$log" 2>&1
        status=$?
    fi

    if [ "$status" -ne 0 ]; then
        note_failure "$label seed $seed: exit status $status (see $log)"
        return
    fi
    if grep -qE 'INVARIANT|WARNING: ThreadSanitizer|ERROR: (Address|Leak)Sanitizer|runtime error:' "$log"; then
        note_failure "$label seed $seed: sanitizer or invariant diagnostic in $log"
        return
    fi
    if ! grep -q 'Race finished' "$log"; then
        note_failure "$label seed $seed: the race did not reach the finish line ($log)"
        return
    fi
    if ! grep -q 'invariant checks : passed (0 failures)' "$log"; then
        note_failure "$label seed $seed: the invariant check did not pass ($log)"
    fi
}

if make -s all >"$WORK/build_all.log" 2>&1; then
    build_notes="make all ok"
else
    note_failure "the normal build failed, see $WORK/build_all.log"
    build_notes="make all FAILED"
fi
if make -s tsan >"$WORK/build_tsan.log" 2>&1; then
    build_notes="$build_notes, make tsan ok"
else
    note_failure "the ThreadSanitizer build failed, see $WORK/build_tsan.log"
    build_notes="$build_notes, make tsan FAILED"
fi
if make -s asan >"$WORK/build_asan.log" 2>&1; then
    build_notes="$build_notes, make asan ok"
else
    note_failure "the AddressSanitizer build failed, see $WORK/build_asan.log"
    build_notes="$build_notes, make asan FAILED"
fi

for s in $(seq 1 "$NORMAL"); do
    one_run "normal_$s" ./race "$s" ""
done
for s in $(seq 101 $((100 + TSAN))); do
    one_run "tsan_$s" ./race-tsan "$s" "TSAN_OPTIONS=halt_on_error=1"
done
for s in $(seq 201 $((200 + ASAN))); do
    one_run "asan_$s" ./race-asan "$s" "ASAN_OPTIONS=detect_leaks=1"
done

{
    echo "stability: repeated races with every extension enabled"
    echo "date: $(date '+%Y-%m-%d %H:%M:%S')"
    echo "compiler: $(gcc --version | head -1)"
    echo "command: ./tests/run_stability.sh"
    echo "builds: $build_notes"
    echo "options: $OPTIONS"
    echo "runs: $NORMAL normal + $TSAN ThreadSanitizer + $ASAN AddressSanitizer = $((NORMAL + TSAN + ASAN))"
    echo "seeds: normal 1-$NORMAL, ThreadSanitizer 101-$((100 + TSAN)), AddressSanitizer 201-$((200 + ASAN))"
    echo "per-run logs: $WORK/"
    echo "total failures: $failures"
    if [ "$failures" -eq 0 ]; then
        echo "result: PASS"
    else
        echo "result: FAIL"
        echo "$failed_runs"
    fi
} >"$OUT"

cat "$OUT"

if [ "$failures" -ne 0 ]; then
    exit 1
fi
exit 0
