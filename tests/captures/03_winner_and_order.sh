#!/usr/bin/env bash
# 03_winner_and_order.png
# A four-car race run to the end in the live display, so the final report is
# printed under the last frame: winner, finishing order, per-car events.
cd "$(dirname "$0")/../.." || exit 1
./race -n 4 -l 40 -q 100 -s 40,10,8,6 -a --frame-delay 120 -d 4
sleep 600
