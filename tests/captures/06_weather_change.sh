#!/usr/bin/env bash
# 06_weather_change.png
# A slow animated race with a weather change every 300 ms of simulated time.
cd "$(dirname "$0")/../.." || exit 1
./race -n 3 -l 80 -q 100 -s 24,20,16 -w 300 -a --frame-delay 600 -d 2
sleep 600
