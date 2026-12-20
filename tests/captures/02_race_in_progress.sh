#!/usr/bin/env bash
# 02_race_in_progress.png
# The live display, one frame per 500 ms, snapshot every 2 rounds.
cd "$(dirname "$0")/../.." || exit 1
./race -n 3 -l 60 -q 100 -s 24,20,16 -a --frame-delay 500 -d 2
sleep 600
