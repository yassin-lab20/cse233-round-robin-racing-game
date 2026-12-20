#!/usr/bin/env bash
# 01_configuration.png
# A plain (-A) run stopped after one round, with the output cut to the first
# 44 lines so the configuration table and the initial state stay on screen.
cd "$(dirname "$0")/../.." || exit 1
./race -A -n 3 -l 40 -q 100 -s 20,16,12 -m 1 -d 1 2>&1 | head -46
sleep 600
