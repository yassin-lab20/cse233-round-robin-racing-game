#!/usr/bin/env bash
#
# CSE233 Operating Systems - Round-Robin Racing Game
# Consistency check between the committed evidence and the logs it quotes.
#
# Usage: ./tests/check_docs.sh      (also: make check-docs)
#
# It fails when a sanitizer log is not a completed clean race, when a number in
# REPORT.md or tests/EVIDENCE.md no longer matches the log it came from, or when
# the check count in the documents is stale. Run `make evidence` first: that
# runs the suite and regenerates tests/EVIDENCE.md from the fresh logs.

set -u

cd "$(dirname "$0")/.." || exit 1

LOG=tests/logs
PROBLEMS=0

problem() {
    printf '  FAIL  %s\n' "$1"
    PROBLEMS=$((PROBLEMS + 1))
}
ok() {
    printf '  PASS  %s\n' "$1"
}

# field <logfile> <label>  ->  the number after "label   :"
field() {
    sed -nE "s/^ *$2 *: *([0-9]+).*/\1/p" "$1" | head -1
}

printf '============================================================\n'
printf ' Evidence consistency check\n'
printf '============================================================\n'

# 1. The sanitizer logs must be completed, clean races.
for log in 14_tsan_full 14_asan_full; do
    if [ ! -s "$LOG/$log.log" ]; then
        problem "$LOG/$log.log is missing"
        continue
    fi
    if grep -q 'Race finished - every car reached the finish line' "$LOG/$log.log"; then
        ok "$LOG/$log.log records a completed race"
    else
        problem "$LOG/$log.log does not record a completed race"
    fi
    if grep -qE 'WARNING: ThreadSanitizer|ERROR: (Address|Leak)Sanitizer|runtime error:|INVARIANT' "$LOG/$log.log"; then
        problem "$LOG/$log.log contains a sanitizer or invariant diagnostic"
    else
        ok "$LOG/$log.log is clean"
    fi
done

# 2. EVIDENCE must not quote a grep result the log does not support.
tsan_warnings=$(grep -c 'WARNING: ThreadSanitizer' "$LOG/14_tsan_full.log" 2>/dev/null || true)
asan_errors=$(grep -ciE 'ERROR: (Address|Leak)Sanitizer|runtime error:' "$LOG/14_asan_full.log" 2>/dev/null || true)
if [ "${tsan_warnings:-1}" -eq 0 ] && [ "${asan_errors:-1}" -eq 0 ]; then
    ok "the sanitizer greps quoted in EVIDENCE really return 0"
else
    problem "the sanitizer greps do not return 0 (tsan $tsan_warnings, asan $asan_errors)"
fi
if grep -q "grep -ciE 'ERROR: (Address|Leak)Sanitizer|runtime error:'" tests/EVIDENCE.md; then
    ok "EVIDENCE quotes the ASan grep with -E, so the alternation is a real alternation"
else
    problem "EVIDENCE still quotes the ASan grep without -E"
fi

# 3. REPORT case 2 must match the deterministic quantum logs.
for pair in 50:40 100:20 200:10; do
    q=${pair%%:*}
    want=${pair##*:}
    got=$(sed -nE 's/^ *1\. car 1 .*turns +([0-9]+).*/\1/p' "$LOG/02_quantum_exact_$q.log" | head -1)
    if [ "${got:-?}" = "$want" ]; then
        ok "the $q ms run really takes $want turns"
    else
        problem "the $q ms run takes '${got:-?}' turns, the documents say $want"
    fi
done
if grep -q '40 turns at 50 ms, 20 at 100 ms, 10 at 200 ms' REPORT.md; then
    ok "REPORT section 11 states the same 40/20/10 turn counts"
else
    problem "REPORT section 11 does not state 40 turns at 50 ms, 20 at 100 ms, 10 at 200 ms"
fi

# 4. REPORT case 4 must match the eight-car log.
rounds=$(field "$LOG/04_contention.log" 'rounds run')
turns=$(field "$LOG/04_contention.log" 'turns granted')
if grep -q "Eight cars, $rounds rounds, $turns turns" REPORT.md; then
    ok "REPORT section 11 matches the eight-car log ($rounds rounds, $turns turns)"
else
    problem "REPORT section 11 does not match the eight-car log ($rounds rounds, $turns turns)"
fi

# 5. The check count in the documents must match the last suite run.
checks=$(sed -nE 's/^checks passed: ([0-9]+)$/\1/p' "$LOG/00_summary.txt" | head -1)
if [ -n "$checks" ]; then
    if grep -q "($checks checks)" REPORT.md; then
        ok "REPORT quotes the current check count ($checks)"
    else
        problem "REPORT does not quote the current check count ($checks)"
    fi
    if grep -q "$checks checks passed" tests/EVIDENCE.md; then
        ok "EVIDENCE quotes the current check count ($checks)"
    else
        problem "EVIDENCE does not quote the current check count ($checks)"
    fi
else
    problem "tests/logs/00_summary.txt has no check count (run make test first)"
fi

# 6. Section 13 of the report belongs to the team and must never be touched.
if grep -q '^## 13\. Team contributions' REPORT.md; then
    ok "REPORT section 13 is present and untouched by this tooling"
else
    problem "REPORT section 13 is missing"
fi

printf '\n'
if [ "$PROBLEMS" -eq 0 ]; then
    printf ' evidence check: all documents match the logs\n'
    printf '============================================================\n'
    exit 0
fi
printf ' evidence check: %d problem(s), see above\n' "$PROBLEMS"
printf '============================================================\n'
exit 1
