#!/usr/bin/env bash
# 05_live_animation.png
# The live display with the weather on and a snapshot every round.
cd "$(dirname "$0")/../.." || exit 1
./race -n 3 -l 80 -q 100 -s 24,20,16 -w 400 -a --frame-delay 700 -d 1
sleep 600
