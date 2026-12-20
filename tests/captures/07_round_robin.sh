#!/usr/bin/env bash
# 07_round_robin.mp4 (frames only; capture_screenshots.sh encodes them)
# A slow animated verbose race with every random feature off, so each frame
# shows the round-robin grant order without events to distract from it.
cd "$(dirname "$0")/../.." || exit 1
./race -v -n 3 -l 12 -q 100 -s 20,16,12 -a --frame-delay 700 -d 1 -o 0 -e 0 -b 0 -w 0 -p 0
sleep 600
