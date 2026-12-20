# Round-Robin Racing Game

CSE233 Operating Systems project.

This program simulates a race between multiple cars where each car runs as a
POSIX thread (`pthread`). The main thread acts as the Round-Robin scheduler: it
gives one time quantum to each eligible car in cyclic order, waits for that
turn to finish, and moves on to the next car. All shared race data is protected
by a single mutex (`g_mutex`), and turn handovers use condition variables so
threads block instead of busy-waiting.

Besides the core requirements, we also added the bonus extensions: a weather
thread (clear, rain, fog), random obstacles, boost zones, individual car events
(breakdowns and short boosts), and a live terminal animation.

## Files

| File | Description |
| --- | --- |
| `race.c` | Main source code: scheduler, car threads, weather thread, events, and display. |
| `Makefile` | Build and test targets (`all`, `test`, `stability`, `evidence`, `check-docs`, `tsan`, `asan`, `faultcheck`, `clean`). |
| `README.md` | Setup, compilation, usage, and input format. |
| `REPORT.md` | Project report: design, threads, scheduling, shared variables, tests, and team contributions. |
| `tests/run_tests.sh` | Test suite covering the required cases, extensions, sanitizers, and stability runs. |
| `tests/run_stability.sh` | Runs 40 repeated races across normal, TSan, and ASan builds. |
| `tests/EVIDENCE.md` | Collected test output from `tests/logs/`. |
| `tests/logs/` | Saved logs from test runs. |
| `tests/screenshots/` | Terminal screenshots and a short recording of the Round-Robin order. |
| `tests/check_docs.sh` | Checks that report and evidence numbers still match the logs. |
| `tests/make_evidence.py` | Regenerates `tests/EVIDENCE.md` from `tests/logs/`. |
| `tests/captures/` | Commands used to capture the screenshots. |
| `tests/capture_screenshots.sh` | Script to regenerate screenshots under `Xvfb`. |
| `tests/xwd2png.py` | Helper script to convert X window dumps to PNG. |

## Requirements

- Linux / POSIX system with pthreads (tested on Ubuntu 22.04)
- `gcc` (11.4 or newer) and `make`
- No external libraries needed (only `-pthread`)
- Optional: ThreadSanitizer / AddressSanitizer support in `gcc` for `make tsan` and `make asan`
- ANSI-compatible terminal for live animation (automatically falls back to plain text when redirected to a file)

## Build

```sh
make
```

This compiles with:

```sh
gcc -std=c11 -O2 -Wall -Wextra -pthread race.c -o race -pthread
```

Other useful targets:

```sh
make test         # run the test suite
make stability    # run 40 repeated races (normal, TSan, ASan)
make evidence     # run tests, rebuild tests/EVIDENCE.md, check docs
make check-docs   # verify report/evidence match the logs
make tsan         # build ./race-tsan with ThreadSanitizer
make asan         # build ./race-asan with AddressSanitizer + UBSan
make faultcheck   # build ./race-fault (intentional fault test used by the suite)
make clean        # remove compiled binaries (keeps test logs)
```

## Run

```sh
./race                             # 3 cars, default settings
./race -n 4 -l 60 -q 50 -s 24,18,12,8
./race -o 20 -e 15 -w 400          # more hazards, faster weather changes
./race -v -d 4                     # print every turn, draw track every 4 rounds
./race -o 0 -e 0 -b 0 -w 0 -p 0    # plain round-robin, no random events
./race -m 10                       # stop after 10 rounds
```

Press `Ctrl-C` anytime to stop early. The scheduler stops granting turns, joins
all car threads and the weather thread, cleans up the mutex and condition
variables, and exits cleanly with status 0.

### Command-line options

**Race:**

| Option | Meaning | Default |
| --- | --- | --- |
| `-n`, `--cars N` | Number of car threads (`3` to `8`) | `3` |
| `-l`, `--length L` | Finish-line distance in track units | `100` |
| `-q`, `--quantum MS` | Time quantum in milliseconds of simulated CPU time | `100` |
| `-s`, `--speeds LIST` | Comma-separated base speeds (units/second) | `24,20,16` |
| `-p`, `--pit-every U` | Pit-stop marker every `U` units (`0` disables) | `30` |
| `-m`, `--max-rounds R` | Stop after `R` rounds (`0` = no limit) | `0` |

**Track events:**

| Option | Meaning | Default |
| --- | --- | --- |
| `-o`, `--obstacles PCT` | Obstacle chance per turn in percent (`0` disables) | `8` |
| `-e`, `--events PCT` | Breakdown / short-boost chance per turn in percent (`0` disables) | `6` |
| `-b`, `--boost-every U` | Boost zone every `U` units (`0` disables) | `25` |
| `-B`, `--boost-width W` | Width of each boost zone in units | `6` |
| `-t`, `--boost-turns N` | Turns a boost lasts | `3` |
| `--slow-turns N` | Turns an obstacle slowdown lasts | `2` |
| `-S`, `--seed S` | Random seed for reproducible races | `2026` |

**Weather:**

| Option | Meaning | Default |
| --- | --- | --- |
| `-w`, `--weather-every MS` | Simulated ms between weather changes (`0` keeps weather clear and skips the weather thread) | `1500` |

**Display:**

| Option | Meaning | Default |
| --- | --- | --- |
| `-d`, `--snapshot N` | Redraw the track every `N` rounds | `1` |
| `-a`, `--animate` | Force live terminal animation | auto (tty) |
| `-A`, `--no-animate` | Force plain text output | |
| `--frame-delay MS` | Pause between animation frames in ms | `60` |
| `-v`, `--verbose` | Print one line per turn | off |
| `-f`, `--config FILE` | Load options from a config file | none |
| `-h`, `--help` | Show help message | |

If you pass fewer speeds than cars, the last speed is reused for the rest.
Invalid arguments print an error message and exit with status 1.

## Config file format

You can pass settings in a plain text file using `-f <file>`. Lines are
`key value` pairs; blank lines and `#` comments are ignored. Command-line flags
override values from the file.

```
# race.conf
cars 4
length 80
quantum 50
speeds 20,16,12,8
pit_every 20
obstacles 12
events 8
boost_every 30
boost_width 5
boost_turns 2
slow_turns 2
weather_every 800
seed 42
max_rounds 0
snapshot_every 1000
animate 0
```

| Key | Value |
| --- | --- |
| `cars` | integer `3` to `8` |
| `length` | positive number (track units) |
| `quantum` | positive integer (ms) |
| `speeds` | comma-separated positive numbers (units/second) |
| `pit_every` | `0` or positive number (track units) |
| `obstacles` | integer `0` to `100` (percent per turn) |
| `events` | integer `0` to `100` (percent per turn) |
| `boost_every`, `boost_width` | `0` or positive number (track units) |
| `boost_turns`, `slow_turns` | integer (number of turns) |
| `weather_every` | `0` or positive integer (simulated ms) |
| `seed` | non-negative integer |
| `max_rounds` | `0` or positive integer |
| `snapshot_every` | positive integer |
| `frame_delay` | integer `0` to `5000` (ms) |
| `animate`, `verbose` | `0` or `1` |

## How the simulation works

- **Time quantum:** Measured in **milliseconds of simulated CPU time**. Each
  turn gives one car `quantum` ms and advances it by:
  ```
  delta = base_speed * quantum / 1000 * weather_factor * car_factor
  ```
  The program prints this formula and each car's base movement before the race
  starts.
- **Simulated clock:** The scheduler adds `quantum` ms after every granted turn.
  The weather period uses this clock rather than real wall time, so runs stay
  fast and repeatable.
- **Weather:** Clear (`x1.00`), rain (`x0.75`, hazards `x1.5`), and fog
  (`x0.60`, hazards `x1.2`). The weather thread updates conditions when the
  scheduler asks for an update at the end of a turn, so weather never changes
  mid-turn.
- **Boost zones:** Placed every `boost_every` units (`~` on the track bar).
  Crossing or overlapping an unused zone gives `x1.60` for `boost_turns` turns.
- **Obstacles:** With probability `obstacles`%, a car either loses the turn
  (moves `0`) or gets damaged (`x0.50` for `slow_turns` turns).
- **Individual events:** With probability `events`%, a car either breaks down
  (`blocked` for the next round) or gets a short boost (`x1.50` for
  `boost_turns` turns).
- **Pit stops:** Crossing a pit marker (`|`) puts the car in `blocked` status
  for the next round.
- **Finishing:** Reaching the finish line sets the car to `finished` so it is
  skipped in later rounds. The first car to finish is declared the winner, and
  the remaining cars keep racing to produce the full finishing order.
- **Reproducibility:** All RNG calls happen while holding `g_mutex`, so using
  the same `-S` seed gives the same race.

## Example output

```
 round 15   clock 4200   0/3 finished   next turn: car 1
   order: 1 -> 2 -> 3 -> 1 ...   weather: clear (speed x1.00, changes in 300 ms)
   car 1 [###################..~~~|.........]  22.50/40.00  waiting  turns=14  cpu=1400ms  <== next
   car 2 [##################...~~~|.........]  17.60/40.00  waiting  turns=14  cpu=1400ms
   car 3 [###############......~~~|.........]  15.30/40.00  waiting  turns=14  cpu=1400ms
   last: car 2 hits debris and loses this turn
   legend: # covered   ~ boost zone   | pit marker   waiting/running/finished/blocked
```

When stdout is redirected or `-A` is passed, the same information is printed as
plain text blocks without ANSI escape codes. At the end, the program prints the
winner, finishing order, per-car stats, weather changes, invariant check
results, and the joined thread counts.

## Tests and screenshots

Run the test suite with:

```sh
make test
```

Logs are saved in `tests/logs/` and collected in `tests/EVIDENCE.md`. Screenshots
are in `tests/screenshots/`:

| File | Shows |
| --- | --- |
| `01_configuration.png` | Initial configuration, quantum rule, starting state, and round 1. |
| `02_race_in_progress.png` | Mid-race live frame with weather, boost, and pit stop. |
| `03_winner_and_order.png` | Winner, finishing order, per-car counts, and summary. |
| `04_verbose_turns.png` | Verbose (`-v`) turn-by-turn output. |
| `05_live_animation.png` | Live animation frame with `<== next` marker. |
| `06_weather_change.png` | Frame right after a weather change showing recent events. |
| `07_round_robin.mp4` | Short recording showing the `1 -> 2 -> 3 -> 1` turn order. |

To regenerate the screenshots on Linux you need `Xvfb`, `xfce4-terminal`,
`xdotool`, `xwd`, `ffmpeg`, and Python with Pillow (`./tests/capture_screenshots.sh`).
They are not needed to build, run, or test the program.

## Notes

- Maximum number of cars is `8` (`MAX_CARS` in `race.c`).
- Because the quantum is simulated time, the program finishes quickly instead of
  sleeping for real milliseconds on every turn.
- Using one mutex keeps the code simple and deadlock-free and makes seeded runs
  reproducible.
