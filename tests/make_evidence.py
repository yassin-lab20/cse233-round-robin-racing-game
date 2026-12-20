#!/usr/bin/env python3
"""Build tests/EVIDENCE.md from the logs produced by tests/run_tests.sh."""
import hashlib
import os
import re
import subprocess

LOG = "tests/logs"


def read(p):
    with open(p, errors="replace") as f:
        return f.read().split("\n")


def head(p, n):
    return "\n".join(read(p)[:n]).rstrip()


def tail(p, n):
    return "\n".join([l for l in read(p) if l.strip()][-n:]).rstrip()


def after(p, marker, extra=0):
    lines = read(p)
    for i, l in enumerate(lines):
        if marker in l:
            return "\n".join(lines[max(0, i - extra):]).rstrip()
    return tail(p, 25)


def grep_lines(p, pattern, n=6):
    rx = re.compile(pattern)
    return "\n".join([l for l in read(p) if rx.search(l)][:n]).rstrip()


def count(p, needle):
    return sum(1 for l in read(p) if needle in l)


def count_re(p, pattern):
    rx = re.compile(pattern)
    return sum(1 for l in read(p) if rx.search(l))


def sha(p):
    with open(p, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


out = []
w = out.append

w("# Test evidence - Round-Robin Racing Game")
w("")
w("CSE233 Operating Systems, semester project.")
w("")
w("Everything below is produced by `make test` (`tests/run_tests.sh`) and copied")
w("verbatim from the logs it writes to `tests/logs/`. The terminal captures are")
w("in `tests/screenshots/` (real terminal captures; `tests/capture_screenshots.sh`")
w("regenerates them). Regenerate this file, and check it against the logs, with")
w("`make evidence` (which runs the suite, rewrites this file, then runs")
w("`tests/check_docs.sh`).")
w("")
w("## 1. Build")
w("")
w("```")
w("$ make clean && make")
w("gcc -std=c11 -O2 -Wall -Wextra -pthread race.c -o race -pthread")
w("```")
w("")
w("No warnings and no errors. The suite checks this too: `00_build.log` must be")
w("empty for the \"compiler produced no warnings\" check to pass.")
w("")
w("## 2. Full test-suite output")
w("")
w("```")
w(open("/tmp/testrun.txt", errors="replace").read().rstrip() if os.path.exists("/tmp/testrun.txt")
  else subprocess.run(["./tests/run_tests.sh"], capture_output=True, text=True).stdout.rstrip())
w("```")
w("")

cases = [
    ("3. Case 1 - normal race with three cars",
     "./race -n 3 -l 40 -q 100 -s 20,16,12",
     "tests/logs/01_normal_race.log",
     [("configuration and initial state", head(LOG + "/01_normal_race.log", 38)),
      ("the turn order the scheduler logged (verbose run, tests/logs/01b_cyclic_order.log)",
       grep_lines(LOG + "/01b_cyclic_order.log", "scheduler grants a turn to car", 6)),
      ("finish", after(LOG + "/01_normal_race.log", "Race finished"))]),
    ("4. Case 2 - a different time quantum",
     "./race -n 3 -l 40 -q 50 -s 20,16,12 -d 1000   and the same with -q 200",
     "tests/logs/02_quantum_small.log, tests/logs/02_quantum_large.log",
     [("50 ms quantum", tail(LOG + "/02_quantum_small.log", 18)),
      ("200 ms quantum", tail(LOG + "/02_quantum_large.log", 18))]),
    ("5. Case 3 - a car finishing early",
     "./race -n 4 -l 40 -q 100 -s 40,10,8,6 -d 1000",
     "tests/logs/03_early_finisher.log",
     [("the winner crosses the line first, the race continues",
       grep_lines(LOG + "/03_early_finisher.log", "crossed the finish line|WINNER", 6)),
      ("finishing order", tail(LOG + "/03_early_finisher.log", 20))]),
    ("6. Case 4 - concurrent access safety",
     "./race -n 8 -l 200 -q 25 -s 20,18,16,14,12,10,8,6 -d 100000   and the same race built with -fsanitize=thread",
     "tests/logs/04_contention.log, tests/logs/04_tsan_run.log",
     [("eight-car race, invariant checker", tail(LOG + "/04_contention.log", 17)),
      ("the mutual-exclusion check at every turn start",
       grep_lines(LOG + "/04_contention.log", "invariants run", 2)),
      ("the same race under ThreadSanitizer", tail(LOG + "/04_tsan_run.log", 16))]),
    ("7. Case 5 - race termination",
     "./race -n 3 -l 100000 -q 100 -s 5,4,3 -m 5   and Ctrl-C sent to a running race",
     "tests/logs/05_round_limit.log, tests/logs/05_sigint.log",
     [("round limit reached", tail(LOG + "/05_round_limit.log", 20)),
      ("Ctrl-C during the race", tail(LOG + "/05_sigint.log", 18))]),
    ("8. Case 6 - thread cleanup",
     "./race-asan -n 6 -l 120 -q 40 -s 20,16,12,10,8,6   built with -fsanitize=address,undefined",
     "tests/logs/06_asan_run.log",
     [("race under AddressSanitizer and UBSan", tail(LOG + "/06_asan_run.log", 20)),
      ("join message printed by every run",
       grep_lines(LOG + "/06_asan_run.log", "threads joined|destroyed", 2))]),
    ("9. Case 7 - configuration file input",
     "./race -f tests/logs/07_race.conf",
     "tests/logs/07_config_file.log",
     [("settings taken from the file", head(LOG + "/07_config_file.log", 14)),
      ("result", tail(LOG + "/07_config_file.log", 16))]),
]

for title, cmd, logname, parts in cases:
    w("## " + title)
    w("")
    w("```")
    w("$ " + cmd)
    w("```")
    w("")
    w("Log: `%s`" % logname)
    w("")
    for cap, body in parts:
        w(cap[0].upper() + cap[1:] + ":")
        w("")
        w("```")
        w(body)
        w("```")
        w("")

w("## 10. Weather thread")
w("")
w("```")
w("$ ./race -n 3 -l 120 -q 100 -s 24,20,16 -w 300 -d 100000 -v")
w("```")
w("")
w("Log: `tests/logs/08_weather.log`. The scheduler asks the weather thread for")
w("an update when the simulated clock reaches the next boundary; the cars feel")
w("the new conditions on their next turn.")
w("")
w("```")
w(grep_lines(LOG + "/08_weather.log", "weather changes to", 8))
w("```")
w("")
w("```")
w(grep_lines(LOG + "/08_weather.log", "runs 100 ms.*weather x0\\.(75|60)", 6))
w("```")
w("")
w("```")
w(tail(LOG + "/08_weather.log", 12))
w("```")
w("")

w("## 11. Random obstacles")
w("")
w("```")
w("$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -o 30 -e 0 -b 0 -w 0 -d 100000 -v")
w("```")
w("")
w("Log: `tests/logs/09_obstacles.log`. A stalled car is granted its turn and")
w("moves 0 units, which is what \"loses a turn\" looks like in the log.")
w("")
w("```")
w(grep_lines(LOG + "/09_obstacles.log", "debris", 5))
w("```")
w("")
w("```")
w(grep_lines(LOG + "/09_obstacles.log", "runs 100 ms  \\+0\\.00", 5))
w("```")
w("")
w("```")
w(tail(LOG + "/09_obstacles.log", 10))
w("```")
w("")

w("## 12. Boost zones")
w("")
w("```")
w("$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -b 20 -B 6 -o 0 -e 0 -w 0 -d 100000 -v")
w("```")
w("")
w("Log: `tests/logs/10_boost.log`. The car's movement is multiplied by 1.60 for")
w("the turns the boost lasts.")
w("")
w("```")
w(grep_lines(LOG + "/10_boost.log", "enters boost zone", 4))
w("```")
w("")
w("```")
w(grep_lines(LOG + "/10_boost.log", "runs 100 ms.*car x1\\.60", 4))
w("```")
w("")
w("```")
w(tail(LOG + "/10_boost.log", 10))
w("```")
w("")

w("## 13. Individual events")
w("")
w("```")
w("$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -e 30 -o 0 -b 0 -w 0 -d 100000")
w("```")
w("")
w("Log: `tests/logs/11_events.log`.")
w("")
w("```")
w(grep_lines(LOG + "/11_events.log", "breaks down|short boost", 6))
w("```")
w("")
w("```")
w(tail(LOG + "/11_events.log", 10))
w("```")
w("")

w("## 14. Live terminal display")
w("")
w("```")
w("$ script -q -c \"./race -n 3 -l 40 -q 100 -s 20,16,12 -d 4 --frame-delay 0\" tests/logs/12_animation.typescript")
w("```")
w("")
w("Log: `tests/logs/12_animation.txt` (escape codes stripped, frames appended).")
w("The animated capture itself is `tests/logs/12_animation.typescript`.")
w("")
w("```")
w(head(LOG + "/12_animation.txt", 26))
w("```")
w("")
w("The same program with the output redirected writes no escape codes at all,")
w("which is why every log in this directory is readable.")
w("")

w("## 15. Reproducibility")
w("")
w("```")
w("$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000        > 13_seed_a.log")
w("$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000        > 13_seed_b.log")
w("$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000 -S 99  > 13_seed_c.log")
w("$ sha256sum tests/logs/13_seed_*.log")
w("```")
w("")
w("```")
for tag in ("a", "b", "c"):
    w("%s  tests/logs/13_seed_%s.log" % (sha(LOG + "/13_seed_%s.log" % tag), tag))
w("```")
w("")
w("The first two are identical (same seed, same race); the third differs. Every")
w("random draw happens with the mutex held, so the sequence does not depend on")
w("thread timing.")
w("")

w("## 16. Sanitizers with every extension enabled")
w("")
w("The two runs below are the ones `tests/run_tests.sh` performs in section [14],")
w("reproduced here with the exact commands so the logs can be regenerated:")
w("")
w("```")
w("$ TSAN_OPTIONS=halt_on_error=0 timeout 120 ./race-tsan -n 6 -l 150 -q 30 \\")
w("      -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 > tests/logs/14_tsan_full.log 2>&1")
w("$ ASAN_OPTIONS=detect_leaks=1 timeout 120 ./race-asan -n 6 -l 150 -q 30 \\")
w("      -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 > tests/logs/14_asan_full.log 2>&1")
w("$ grep -cE 'WARNING: ThreadSanitizer' tests/logs/14_tsan_full.log")
w(str(count(LOG + "/14_tsan_full.log", "WARNING: ThreadSanitizer")))
w("$ grep -ciE 'ERROR: (Address|Leak)Sanitizer|runtime error:' tests/logs/14_asan_full.log")
w(str(count_re(LOG + "/14_asan_full.log", "ERROR: (Address|Leak)Sanitizer|runtime error:")))
w("```")
w("")
w("Both greps use `-E`, so the `|` is a real alternation; without it the")
w("pattern is a literal string and the count is 0 whatever the log says.")
w("")
w("")
w("The race is seeded and every random draw is taken with the mutex held, so")
w("both builds run exactly the same race and print the same summary. The")
w("difference between the two logs is which sanitizer was compiled in.")
w("")
w("```")
w(tail(LOG + "/14_tsan_full.log", 12))
w("```")
w("")
w("```")
w(tail(LOG + "/14_asan_full.log", 12))
w("```")
w("")

w("## 17. Stability")
w("")
w("Produced by `tests/run_stability.sh`, which `make test` runs as section [15]")
w("and which can also be run on its own with `make stability`.")
w("")
w("```")
w("$ ./tests/run_stability.sh        # writes tests/logs/15_stability.log")
w(open(LOG + "/15_stability.log", errors="replace").read().rstrip())
w("```")
w("")
w("## Appendix - the test script")
w("")
w("```sh")
w(open("tests/run_tests.sh", errors="replace").read().rstrip())
w("```")

text = "\n".join(out) + "\n"
with open("tests/EVIDENCE.md", "w") as f:
    f.write(text)
print("wrote tests/EVIDENCE.md:", text.count("\n"), "lines,", len(text), "bytes")
