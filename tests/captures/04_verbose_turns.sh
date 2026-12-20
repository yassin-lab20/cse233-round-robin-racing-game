#!/usr/bin/env bash
# 04_verbose_turns.png
# Plain output with -v: every grant and every car's turn, then the report.
cd "$(dirname "$0")/../.." || exit 1
./race -v -n 3 -l 20 -q 100 -s 20,16,12 -d 100000 -o 0 -e 0 -b 0 -w 0 -p 0 -m 3
sleep 600
