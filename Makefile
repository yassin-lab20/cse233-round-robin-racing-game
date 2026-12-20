# CSE233 Operating Systems - Round-Robin Racing Game
#
#   make            build ./race with the required flags
#   make test       run the full test suite (six required cases, every
#                   extension, both sanitizers and the stability run)
#   make stability  repeated races across the normal, TSan and ASan builds
#   make evidence   run the suite, regenerate tests/EVIDENCE.md, check the docs
#   make check-docs fail if REPORT.md or EVIDENCE.md no longer match the logs
#   make tsan       build ./race-tsan with ThreadSanitizer
#   make asan       build ./race-asan with AddressSanitizer + UBSan
#   make clean      remove the binaries (the test logs are kept: they are the
#                   evidence that EVIDENCE.md quotes)

CC       = gcc
CFLAGS   = -std=c11 -O2 -Wall -Wextra -pthread $(EXTRA_CFLAGS)
LDLIBS   = -pthread

TARGET   = race
SANFLAGS = -std=c11 -O1 -g -Wall -Wextra -pthread

.PHONY: all test stability evidence check-docs tsan asan faultcheck clean

all: $(TARGET)

$(TARGET): race.c
	$(CC) $(CFLAGS) race.c -o $(TARGET) $(LDLIBS)

race-tsan: race.c
	$(CC) $(SANFLAGS) -fsanitize=thread race.c -o race-tsan $(LDLIBS)

race-asan: race.c
	$(CC) $(SANFLAGS) -fsanitize=address,undefined race.c -o race-asan $(LDLIBS)

# A deliberately broken build: on the third grant it marks a second car
# RUNNING, so the turn-start invariant has something to catch. The test suite
# uses it to show that the mutual-exclusion check is not vacuous.
race-fault: race.c
	$(CC) $(SANFLAGS) -DRACE_FAULT_INJECT race.c -o race-fault $(LDLIBS)

tsan: race-tsan
asan: race-asan
faultcheck: race-fault

test: $(TARGET)
	bash ./tests/run_tests.sh

stability: $(TARGET) race-tsan race-asan
	bash ./tests/run_stability.sh

evidence: $(TARGET)
	bash ./tests/run_tests.sh >/tmp/testrun.txt 2>&1 || { cat /tmp/testrun.txt; exit 1; }
	cat /tmp/testrun.txt
	python3 tests/make_evidence.py
	bash ./tests/check_docs.sh

check-docs:
	bash ./tests/check_docs.sh

clean:
	rm -f $(TARGET) race-tsan race-asan race-fault
