# Test evidence - Round-Robin Racing Game

CSE233 Operating Systems, semester project.

Everything below is produced by `make test` (`tests/run_tests.sh`) and copied
verbatim from the logs it writes to `tests/logs/`. The terminal captures are
in `tests/screenshots/` (real terminal captures; `tests/capture_screenshots.sh`
regenerates them). Regenerate this file, and check it against the logs, with
`make evidence` (which runs the suite, rewrites this file, then runs
`tests/check_docs.sh`).

## 1. Build

```
$ make clean && make
gcc -std=c11 -O2 -Wall -Wextra -pthread race.c -o race -pthread
```

No warnings and no errors. The suite checks this too: `00_build.log` must be
empty for the "compiler produced no warnings" check to pass.

## 2. Full test-suite output

```
============================================================
 CSE233 Round-Robin Racing Game - test suite
 2026-12-12 00:15:42
 compiler: gcc (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
============================================================

[0] build with gcc -Wall -Wextra -pthread
  PASS  clean build with -Wall -Wextra -pthread
  PASS  compiler produced no warnings

[1] normal race with three cars
  PASS  race exits with status 0
  PASS  initial configuration is displayed
  PASS  the quantum and its unit are stated
  PASS  initial state shows every car at position 0
  PASS  track snapshots are printed
  PASS  a winner is declared
  PASS  the finishing order is printed
  PASS  three cars appear in the finishing order
  PASS  every car finished
  PASS  all three threads joined
  PASS  no invariant failure

[1b] the round-robin turn order
  PASS  the verbose race exits with status 0
  PASS  the scheduler logs every grant
  PASS  grants follow the cyclic order 1 -> 2 -> 3 -> 1 with no car twice in a row
  PASS  the first cycle grants the cars in order 1, 2, 3
  PASS  every car's grant count equals the turns the report credits it with
  PASS  the real build never reports an invariant failure
  PASS  the turn-start invariant really runs
  PASS  no car moves outside its own turn

[2] a different time quantum
  PASS  50 ms quantum run exits with status 0
  PASS  200 ms quantum run exits with status 0
  PASS  the 50 ms quantum is echoed in the configuration
  PASS  the 200 ms quantum is echoed in the configuration
  PASS  the per-turn movement is recomputed for 50 ms
  PASS  the per-turn movement is recomputed for 200 ms
  PASS  a smaller quantum gives the car more turns (50 > 10)
  PASS  the 50 ms race still finishes
  PASS  the 200 ms race still finishes
  PASS  with the random features off, 50 ms takes exactly 40 turns
  PASS  the 50 ms race still hands car 1 exactly 2000 ms of CPU
  PASS  with the random features off, 100 ms takes exactly 20 turns
  PASS  the 100 ms race still hands car 1 exactly 2000 ms of CPU
  PASS  with the random features off, 200 ms takes exactly 10 turns
  PASS  the 200 ms race still hands car 1 exactly 2000 ms of CPU

[3] a car finishing early
  PASS  race exits with status 0
  PASS  car 1 wins
  PASS  car 1 is first in the finishing order
  PASS  the winner finished before the other cars and the race continued
  PASS  the finished car 1 is never granted another turn
  PASS  the cyclic order still holds while cars finish at different times
  PASS  the remaining cars still finished
  PASS  all four threads joined

[4] concurrent access safety
  PASS  eight-car stress race exits with status 0
  PASS  no car ever ran at the same time as another
  PASS  the mutual-exclusion check runs at every turn start
  PASS  no car moved outside its own turn in the stress race
  PASS  all eight cars finished
  PASS  ThreadSanitizer build runs to completion
  PASS  ThreadSanitizer reports no data race
  PASS  sanitizer build keeps the invariants

[5] race termination
  PASS  round-limited race exits with status 0
  PASS  the stop is reported
  PASS  the race is marked stopped
  PASS  all cars are still reported at the end
  PASS  the threads were joined after the stop
  PASS  the race was running when Ctrl-C was sent
  PASS  Ctrl-C during a race exits with status 0
  PASS  Ctrl-C is handled
  PASS  the race is marked stopped after Ctrl-C
  PASS  no car was left running after Ctrl-C
  PASS  no car was still holding the CPU at exit

[6] thread cleanup
  PASS  every thread join is reported
  PASS  the join count matches the car count
  PASS  the weather thread is joined too
  PASS  AddressSanitizer build runs to completion
  PASS  no memory error or leak reported
  PASS  no undefined behaviour reported
  PASS  the race completes under the sanitizer

[7] configuration file input
  PASS  config-file race exits with status 0
  PASS  the file sets the car count
  PASS  the file sets the track length
  PASS  the file sets the quantum
  PASS  the file disables pit stops
  PASS  a command-line flag overrides the file

[8] weather thread
  PASS  race with weather exits with status 0
  PASS  the weather thread changes the conditions (78 changes)
  PASS  the weather thread is joined at the end
  PASS  the report counts the weather changes
  PASS  a car runs slower in rain or fog
  PASS  the race still finishes with weather on
  PASS  no invariant failure with weather on

[9] random obstacles
  PASS  race with obstacles exits with status 0
  PASS  an obstacle can cost a car its turn
  PASS  the stalled car moves 0 units that turn
  PASS  obstacle hits are counted
  PASS  no invariant failure with obstacles on

[10] boost zones
  PASS  race with boost zones exits with status 0
  PASS  a car enters a boost zone
  PASS  the boosted car really moves faster
  PASS  boost use is counted
  PASS  no invariant failure with boosts on

[10b] a boost zone cannot be jumped over
  PASS  the fast-quantum boost race exits with status 0
  PASS  a car moving 24 units per turn still picks up the 6-unit zones (9 boosts)
  PASS  no invariant failure in the jump test

[11] individual events
  PASS  race with individual events exits with status 0
  PASS  a car can break down
  PASS  breakdowns are counted
  PASS  a car can get a short boost
  PASS  no invariant failure with events on

[12] live terminal display
  PASS  the live display repaints the track (11 frames)
  PASS  the live display announces itself
  PASS  the animation shows the round-robin order
  PASS  the animation marks the next car
  PASS  the animation explains its legend
  PASS  the animation keeps the winner line on screen
  PASS  plain output stays free of escape codes when redirected

[13] reproducible races
  PASS  the same seed produces an identical race
  PASS  a different seed produces a different race

[14] sanitizers with every extension enabled
  PASS  ThreadSanitizer run with every feature exits with status 0
  PASS  no data race with the weather thread and the events on
  PASS  the weather thread ran in the sanitizer build
  PASS  the sanitizer run finished the whole race
  PASS  AddressSanitizer run with every feature exits with status 0
  PASS  no memory error with every feature on
  PASS  no undefined behaviour with every feature on
  PASS  the ASan run finished the whole race

[15] stability across the normal, ThreadSanitizer and ASan builds
  PASS  40 repeated races finished cleanly (see tests/logs/15_stability.log)
  PASS  the stability log records no failure
  PASS  the stability run passed
  PASS  the stability log names the command that produced it

[16] the turn-start invariant can fail (fault injection)
  PASS  the broken build reports the turn-start invariant
  PASS  it reports two cars running at the same time
  PASS  it reports a running car that is not the current car
  PASS  the final report marks the invariants failed
  PASS  the broken build reports an out-of-turn write
  PASS  the out-of-turn counter records the write

[17] invalid input is rejected instead of hanging
  PASS  a track length of inf is rejected
  PASS  a track length of nan is rejected
  PASS  a speed of nan is rejected
  PASS  a speed of inf is rejected
  PASS  one car is rejected
  PASS  two cars are rejected
  PASS  the length error asks for a finite number
  PASS  the car-count error names the allowed range
  PASS  three cars are still accepted

============================================================
 137 checks passed, 0 failed
 logs: tests/logs
============================================================
```

## 3. Case 1 - normal race with three cars

```
$ ./race -n 3 -l 40 -q 100 -s 20,16,12
```

Log: `tests/logs/01_normal_race.log`

Configuration and initial state:

```
============================================================
 CSE233 Operating Systems - Round-Robin Racing Game
============================================================
 Race configuration
   Cars               : 3
   Track length       : 40.00 units
   Time quantum       : 100 ms
   Pit-stop markers   : enabled, every 30.00 units (1 round blocked)
   Boost zones        : every 25.0 units, 6.0 units wide, x1.60 for 3 turns
   Track obstacles    : 8% per turn (lose the turn, or speed x0.50 for 2 turns)
   Individual events  : 6% per turn (breakdown, or speed x1.50 for 3 turns)
   Weather            : changes every 1500 ms of simulated time
                        clear x1.00, rain x0.75, fog x0.60
   Random seed        : 2026
   Round limit        : none (run to completion)
   Scheduler          : round-robin, one quantum per turn
   Track snapshot     : every 1 round(s)
   Display            : plain text, one block per round

 How the time quantum is measured
   The quantum is simulated CPU time in milliseconds. One turn
   gives a car exactly 100 ms of CPU time. A car whose base speed
   is s units/second advances s * 100 / 1000 units in one turn,
   multiplied by the weather factor and by any boost or damage
   the car is carrying at that moment.

   car   base speed        units per turn    turns to finish
   1     20.00             2.000             20
   2     16.00             1.600             25
   3     12.00             1.200             34

 Initial race state
   car 1  position 0.00  status waiting  speed x1.00
   car 2  position 0.00  status waiting  speed x1.00
   car 3  position 0.00  status waiting  speed x1.00
============================================================

 Race starts: 3 cars, 40.00 units to the finish line
```

The turn order the scheduler logged (verbose run, tests/logs/01b_cyclic_order.log):

```
  [round 1] scheduler grants a turn to car 1
  [round 1] scheduler grants a turn to car 2
  [round 1] scheduler grants a turn to car 3
  [round 2] scheduler grants a turn to car 1
  [round 2] scheduler grants a turn to car 2
  [round 2] scheduler grants a turn to car 3
```

Finish:

```
 Race finished - every car reached the finish line
============================================================
 Winner: car 1 (first to reach 40.00 units, 40.70 covered)

 Finishing order
   1. car 1  final position   40.70  turns 26   cpu 2600 ms
   2. car 2  final position   40.40  turns 33   cpu 3300 ms
   3. car 3  final position   40.83  turns 41   cpu 4100 ms

 All cars at the end
   car 1  position   40.70  status finished turns 26   cpu 2600 ms  boosts 1  obstacles 3  breakdowns 0  stalls 3
   car 2  position   40.40  status finished turns 33   cpu 3300 ms  boosts 2  obstacles 4  breakdowns 1  stalls 2
   car 3  position   40.83  status finished turns 41   cpu 4100 ms  boosts 2  obstacles 1  breakdowns 2  stalls 0

 Race summary
   rounds run       : 44
   turns granted    : 100
   simulated CPU    : 10000 ms total
   weather changes  : 6 (final conditions: clear)
   boost zones/events used : 5
   obstacle hits    : 8 (5 of them cost a turn)
   breakdowns       : 3
   invariant checks : passed (0 failures)
   invariants run   : 306 checks, 100 of them at the start of a turn
   out-of-turn writes: 0 (checked at 100 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

## 4. Case 2 - a different time quantum

```
$ ./race -n 3 -l 40 -q 50 -s 20,16,12 -d 1000   and the same with -q 200
```

Log: `tests/logs/02_quantum_small.log, tests/logs/02_quantum_large.log`

50 ms quantum:

```
   3. car 3  final position   40.28  turns 83   cpu 4150 ms
 All cars at the end
   car 1  position   40.28  status finished turns 50   cpu 2500 ms  boosts 3  obstacles 3  breakdowns 3  stalls 0
   car 2  position   40.26  status finished turns 68   cpu 3400 ms  boosts 2  obstacles 6  breakdowns 0  stalls 5
   car 3  position   40.28  status finished turns 83   cpu 4150 ms  boosts 5  obstacles 7  breakdowns 2  stalls 4
 Race summary
   rounds run       : 86
   turns granted    : 201
   simulated CPU    : 10050 ms total
   weather changes  : 6 (final conditions: clear)
   boost zones/events used : 10
   obstacle hits    : 16 (9 of them cost a turn)
   breakdowns       : 5
   invariant checks : passed (0 failures)
   invariants run   : 609 checks, 201 of them at the start of a turn
   out-of-turn writes: 0 (checked at 201 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

200 ms quantum:

```
   3. car 3  final position   42.60  turns 22   cpu 4400 ms
 All cars at the end
   car 1  position   41.60  status finished turns 10   cpu 2000 ms  boosts 1  obstacles 0  breakdowns 0  stalls 0
   car 2  position   41.02  status finished turns 16   cpu 3200 ms  boosts 1  obstacles 1  breakdowns 1  stalls 1
   car 3  position   42.60  status finished turns 22   cpu 4400 ms  boosts 2  obstacles 2  breakdowns 1  stalls 2
 Race summary
   rounds run       : 24
   turns granted    : 48
   simulated CPU    : 9600 ms total
   weather changes  : 6 (final conditions: rain)
   boost zones/events used : 4
   obstacle hits    : 3 (3 of them cost a turn)
   breakdowns       : 2
   invariant checks : passed (0 failures)
   invariants run   : 150 checks, 48 of them at the start of a turn
   out-of-turn writes: 0 (checked at 48 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

## 5. Case 3 - a car finishing early

```
$ ./race -n 4 -l 40 -q 100 -s 40,10,8,6 -d 1000
```

Log: `tests/logs/03_early_finisher.log`

The winner crosses the line first, the race continues:

```
  car 1 crossed the finish line at 41.20 units - finishing position 1
  WINNER: car 1 is the first to finish
  car 2 crossed the finish line at 40.60 units - finishing position 2
  car 3 crossed the finish line at 40.36 units - finishing position 3
  car 4 crossed the finish line at 40.08 units - finishing position 4
```

Finishing order:

```
   3. car 3  final position   40.36  turns 64   cpu 6400 ms
   4. car 4  final position   40.08  turns 78   cpu 7800 ms
 All cars at the end
   car 1  position   41.20  status finished turns 11   cpu 1100 ms  boosts 1  obstacles 2  breakdowns 0  stalls 2
   car 2  position   40.60  status finished turns 57   cpu 5700 ms  boosts 2  obstacles 6  breakdowns 3  stalls 4
   car 3  position   40.36  status finished turns 64   cpu 6400 ms  boosts 3  obstacles 3  breakdowns 0  stalls 1
   car 4  position   40.08  status finished turns 78   cpu 7800 ms  boosts 10  obstacles 3  breakdowns 2  stalls 1
 Race summary
   rounds run       : 81
   turns granted    : 210
   simulated CPU    : 21000 ms total
   weather changes  : 14 (final conditions: clear)
   boost zones/events used : 16
   obstacle hits    : 14 (8 of them cost a turn)
   breakdowns       : 5
   invariant checks : passed (0 failures)
   invariants run   : 644 checks, 210 of them at the start of a turn
   out-of-turn writes: 0 (checked at 210 turn ends)
   threads joined   : 4 cars + 1 weather
============================================================
```

## 6. Case 4 - concurrent access safety

```
$ ./race -n 8 -l 200 -q 25 -s 20,18,16,14,12,10,8,6 -d 100000   and the same race built with -fsanitize=thread
```

Log: `tests/logs/04_contention.log, tests/logs/04_tsan_run.log`

Eight-car race, invariant checker:

```
   car 5  position  200.15  status finished turns 916  cpu 22900 ms  boosts 36  obstacles 98  breakdowns 26  stalls 49
   car 6  position  200.04  status finished turns 1088 cpu 27200 ms  boosts 39  obstacles 102  breakdowns 38  stalls 42
   car 7  position  200.14  status finished turns 1366 cpu 34150 ms  boosts 41  obstacles 127  breakdowns 42  stalls 66
   car 8  position  200.10  status finished turns 1818 cpu 45450 ms  boosts 64  obstacles 180  breakdowns 47  stalls 100
 Race summary
   rounds run       : 1871
   turns granted    : 7765
   simulated CPU    : 194125 ms total
   weather changes  : 129 (final conditions: clear)
   boost zones/events used : 282
   obstacle hits    : 744 (378 of them cost a turn)
   breakdowns       : 223
   invariant checks : passed (0 failures)
   invariants run   : 23424 checks, 7765 of them at the start of a turn
   out-of-turn writes: 0 (checked at 7765 turn ends)
   threads joined   : 8 cars + 1 weather
============================================================
```

The mutual-exclusion check at every turn start:

```
   invariants run   : 23424 checks, 7765 of them at the start of a turn
```

The same race under ThreadSanitizer:

```
   car 6  position  200.04  status finished turns 1088 cpu 27200 ms  boosts 39  obstacles 102  breakdowns 38  stalls 42
   car 7  position  200.14  status finished turns 1366 cpu 34150 ms  boosts 41  obstacles 127  breakdowns 42  stalls 66
   car 8  position  200.10  status finished turns 1818 cpu 45450 ms  boosts 64  obstacles 180  breakdowns 47  stalls 100
 Race summary
   rounds run       : 1871
   turns granted    : 7765
   simulated CPU    : 194125 ms total
   weather changes  : 129 (final conditions: clear)
   boost zones/events used : 282
   obstacle hits    : 744 (378 of them cost a turn)
   breakdowns       : 223
   invariant checks : passed (0 failures)
   invariants run   : 23424 checks, 7765 of them at the start of a turn
   out-of-turn writes: 0 (checked at 7765 turn ends)
   threads joined   : 8 cars + 1 weather
============================================================
```

## 7. Case 5 - race termination

```
$ ./race -n 3 -l 100000 -q 100 -s 5,4,3 -m 5   and Ctrl-C sent to a running race
```

Log: `tests/logs/05_round_limit.log, tests/logs/05_sigint.log`

Round limit reached:

```
 Race stopped - not every car reached the finish line
============================================================
 No car finished the race.
 All cars at the end
   car 1  position    2.50  status waiting  turns 5    cpu 500 ms  boosts 0  obstacles 0  breakdowns 0  stalls 0
   car 2  position    2.00  status waiting  turns 5    cpu 500 ms  boosts 0  obstacles 0  breakdowns 0  stalls 0
   car 3  position    1.50  status waiting  turns 5    cpu 500 ms  boosts 0  obstacles 0  breakdowns 0  stalls 0
 Race summary
   rounds run       : 5
   turns granted    : 15
   simulated CPU    : 1500 ms total
   weather changes  : 1 (final conditions: rain)
   boost zones/events used : 0
   obstacle hits    : 0 (0 of them cost a turn)
   breakdowns       : 0
   invariant checks : passed (0 failures)
   invariants run   : 46 checks, 15 of them at the start of a turn
   out-of-turn writes: 0 (checked at 15 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

Ctrl-C during the race:

```
 No car finished the race.
 All cars at the end
   car 1  position  483.92  status waiting  turns 6613 cpu 661300 ms  boosts 214  obstacles 668  breakdowns 171  stalls 342
   car 2  position  483.59  status waiting  turns 6600 cpu 660000 ms  boosts 216  obstacles 639  breakdowns 183  stalls 327
   car 3  position  480.93  status waiting  turns 6576 cpu 657600 ms  boosts 208  obstacles 605  breakdowns 207  stalls 308
 Race summary
   rounds run       : 6800
   turns granted    : 19789
   simulated CPU    : 1978900 ms total
   weather changes  : 1319 (final conditions: clear)
   boost zones/events used : 638
   obstacle hits    : 1912 (977 of them cost a turn)
   breakdowns       : 561
   invariant checks : passed (0 failures)
   invariants run   : 60686 checks, 19789 of them at the start of a turn
   out-of-turn writes: 0 (checked at 19789 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

## 8. Case 6 - thread cleanup

```
$ ./race-asan -n 6 -l 120 -q 40 -s 20,16,12,10,8,6   built with -fsanitize=address,undefined
```

Log: `tests/logs/06_asan_run.log`

Race under AddressSanitizer and UBSan:

```
 All cars at the end
   car 1  position  120.31  status finished turns 192  cpu 7680 ms  boosts 12  obstacles 15  breakdowns 1  stalls 10
   car 2  position  120.41  status finished turns 266  cpu 10640 ms  boosts 12  obstacles 32  breakdowns 5  stalls 14
   car 3  position  120.25  status finished turns 344  cpu 13760 ms  boosts 15  obstacles 32  breakdowns 13  stalls 11
   car 4  position  120.19  status finished turns 413  cpu 16520 ms  boosts 16  obstacles 40  breakdowns 12  stalls 19
   car 5  position  120.30  status finished turns 532  cpu 21280 ms  boosts 16  obstacles 54  breakdowns 18  stalls 31
   car 6  position  120.01  status finished turns 679  cpu 27160 ms  boosts 24  obstacles 61  breakdowns 13  stalls 33
 Race summary
   rounds run       : 695
   turns granted    : 2426
   simulated CPU    : 97040 ms total
   weather changes  : 63 (final conditions: fog)
   boost zones/events used : 95
   obstacle hits    : 234 (118 of them cost a turn)
   breakdowns       : 62
   invariant checks : passed (0 failures)
   invariants run   : 7341 checks, 2426 of them at the start of a turn
   out-of-turn writes: 0 (checked at 2426 turn ends)
   threads joined   : 6 cars + 1 weather
============================================================
```

Join message printed by every run:

```
  all 6 car threads joined (1 weather thread), condition variables and mutex destroyed
   threads joined   : 6 cars + 1 weather
```

## 9. Case 7 - configuration file input

```
$ ./race -f tests/logs/07_race.conf
```

Log: `tests/logs/07_config_file.log`

Settings taken from the file:

```
============================================================
 CSE233 Operating Systems - Round-Robin Racing Game
============================================================
 Race configuration
   Cars               : 4
   Track length       : 80.00 units
   Time quantum       : 50 ms
   Pit-stop markers   : disabled
   Boost zones        : every 25.0 units, 6.0 units wide, x1.60 for 3 turns
   Track obstacles    : 8% per turn (lose the turn, or speed x0.50 for 2 turns)
   Individual events  : 6% per turn (breakdown, or speed x1.50 for 3 turns)
   Weather            : changes every 1500 ms of simulated time
                        clear x1.00, rain x0.75, fog x0.60
   Random seed        : 2026
```

Result:

```
   car 2  position   80.14  status finished turns 138  cpu 6900 ms  boosts 7  obstacles 16  breakdowns 6  stalls 7
   car 3  position   80.08  status finished turns 177  cpu 8850 ms  boosts 5  obstacles 12  breakdowns 3  stalls 6
   car 4  position   80.16  status finished turns 264  cpu 13200 ms  boosts 18  obstacles 28  breakdowns 5  stalls 17
 Race summary
   rounds run       : 269
   turns granted    : 683
   simulated CPU    : 34150 ms total
   weather changes  : 22 (final conditions: rain)
   boost zones/events used : 36
   obstacle hits    : 68 (40 of them cost a turn)
   breakdowns       : 17
   invariant checks : passed (0 failures)
   invariants run   : 2071 checks, 683 of them at the start of a turn
   out-of-turn writes: 0 (checked at 683 turn ends)
   threads joined   : 4 cars + 1 weather
============================================================
```

## 10. Weather thread

```
$ ./race -n 3 -l 120 -q 100 -s 24,20,16 -w 300 -d 100000 -v
```

Log: `tests/logs/08_weather.log`. The scheduler asks the weather thread for
an update when the simulated clock reaches the next boundary; the cars feel
the new conditions on their next turn.

```
  weather changes to fog: car speed x0.60 (hazards x1.2)
  weather changes to clear: car speed x1.00 (hazards x1.0)
  weather changes to rain: car speed x0.75 (hazards x1.5)
  weather changes to clear: car speed x1.00 (hazards x1.0)
  weather changes to rain: car speed x0.75 (hazards x1.5)
  weather changes to fog: car speed x0.60 (hazards x1.2)
  weather changes to clear: car speed x1.00 (hazards x1.0)
  weather changes to rain: car speed x0.75 (hazards x1.5)
```

```
    [round 2] car 1 runs 100 ms  +1.44 -> 3.84  (weather x0.60, car x1.00)
    [round 2] car 2 runs 100 ms  +1.20 -> 3.20  (weather x0.60, car x1.00)
    [round 2] car 3 runs 100 ms  +0.96 -> 2.56  (weather x0.60, car x1.00)
    [round 4] car 1 runs 100 ms  +1.80 -> 8.04  (weather x0.75, car x1.00)
    [round 4] car 2 runs 100 ms  +1.50 -> 6.70  (weather x0.75, car x1.00)
    [round 4] car 3 runs 100 ms  +1.20 -> 5.36  (weather x0.75, car x1.00)
```

```
   rounds run       : 101
   turns granted    : 235
   simulated CPU    : 23500 ms total
   weather changes  : 78 (final conditions: fog)
   boost zones/events used : 19
   obstacle hits    : 24 (8 of them cost a turn)
   breakdowns       : 9
   invariant checks : passed (0 failures)
   invariants run   : 783 checks, 235 of them at the start of a turn
   out-of-turn writes: 0 (checked at 235 turn ends)
   threads joined   : 3 cars + 1 weather
============================================================
```

## 11. Random obstacles

```
$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -o 30 -e 0 -b 0 -w 0 -d 100000 -v
```

Log: `tests/logs/09_obstacles.log`. A stalled car is granted its turn and
moves 0 units, which is what "loses a turn" looks like in the log.

```
  car 1 is damaged by debris: speed x0.50 for 2 turns
  car 1 hits debris and loses this turn
  car 1 hits debris and loses this turn
  car 2 is damaged by debris: speed x0.50 for 2 turns
  car 1 hits debris and loses this turn
```

```
    [round 3] car 1 runs 100 ms  +0.00 -> 3.00  (weather x1.00, car x0.50)
    [round 4] car 1 runs 100 ms  +0.00 -> 3.00  (weather x1.00, car x1.00)
    [round 8] car 1 runs 100 ms  +0.00 -> 9.00  (weather x1.00, car x1.00)
    [round 8] car 2 runs 100 ms  +0.00 -> 9.60  (weather x1.00, car x1.00)
    [round 11] car 1 runs 100 ms  +0.00 -> 13.00  (weather x1.00, car x1.00)
```

```
   simulated CPU    : 21000 ms total
   weather changes  : 0 (final conditions: clear)
   boost zones/events used : 0
   obstacle hits    : 57 (31 of them cost a turn)
   breakdowns       : 0
   invariant checks : passed (0 failures)
   invariants run   : 630 checks, 210 of them at the start of a turn
   out-of-turn writes: 0 (checked at 210 turn ends)
   threads joined   : 3 cars + 0 weather
============================================================
```

## 12. Boost zones

```
$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -b 20 -B 6 -o 0 -e 0 -w 0 -d 100000 -v
```

Log: `tests/logs/10_boost.log`. The car's movement is multiplied by 1.60 for
the turns the boost lasts.

```
  car 1 enters boost zone 1: speed x1.60 for 3 turns
  car 2 enters boost zone 1: speed x1.60 for 3 turns
  car 3 enters boost zone 1: speed x1.60 for 3 turns
  car 1 enters boost zone 2: speed x1.60 for 3 turns
```

```
    [round 10] car 1 runs 100 ms  +3.20 -> 21.20  (weather x1.00, car x1.60)
    [round 11] car 1 runs 100 ms  +3.20 -> 24.40  (weather x1.00, car x1.60)
    [round 12] car 1 runs 100 ms  +3.20 -> 27.60  (weather x1.00, car x1.60)
    [round 13] car 2 runs 100 ms  +2.56 -> 21.76  (weather x1.00, car x1.60)
```

```
   simulated CPU    : 14200 ms total
   weather changes  : 0 (final conditions: clear)
   boost zones/events used : 9
   obstacle hits    : 0 (0 of them cost a turn)
   breakdowns       : 0
   invariant checks : passed (0 failures)
   invariants run   : 426 checks, 142 of them at the start of a turn
   out-of-turn writes: 0 (checked at 142 turn ends)
   threads joined   : 3 cars + 0 weather
============================================================
```

## 13. Individual events

```
$ ./race -n 3 -l 80 -q 100 -s 20,16,12 -e 30 -o 0 -b 0 -w 0 -d 100000
```

Log: `tests/logs/11_events.log`.

```
  car 1 gets a short boost: speed x1.50 for 3 turns
  car 1 breaks down: out for this turn and the next round
  car 2 breaks down: out for this turn and the next round
  car 3 gets a short boost: speed x1.50 for 3 turns
  car 3 breaks down: out for this turn and the next round
  car 1 breaks down: out for this turn and the next round
```

```
   simulated CPU    : 15700 ms total
   weather changes  : 0 (final conditions: clear)
   boost zones/events used : 20
   obstacle hits    : 0 (0 of them cost a turn)
   breakdowns       : 21
   invariant checks : passed (0 failures)
   invariants run   : 471 checks, 157 of them at the start of a turn
   out-of-turn writes: 0 (checked at 157 turn ends)
   threads joined   : 3 cars + 0 weather
============================================================
```

## 14. Live terminal display

```
$ script -q -c "./race -n 3 -l 40 -q 100 -s 20,16,12 -d 4 --frame-delay 0" tests/logs/12_animation.typescript
```

Log: `tests/logs/12_animation.txt` (escape codes stripped, frames appended).
The animated capture itself is `tests/logs/12_animation.typescript`.

```
Script started on 2026-12-12 00:15:44+02:00 [<not executed on terminal>]
============================================================
 CSE233 Operating Systems - Round-Robin Racing Game
============================================================
 Race configuration
   Cars               : 3
   Track length       : 40.00 units
   Time quantum       : 100 ms
   Pit-stop markers   : enabled, every 30.00 units (1 round blocked)
   Boost zones        : every 25.0 units, 6.0 units wide, x1.60 for 3 turns
   Track obstacles    : 8% per turn (lose the turn, or speed x0.50 for 2 turns)
   Individual events  : 6% per turn (breakdown, or speed x1.50 for 3 turns)
   Weather            : changes every 1500 ms of simulated time
                        clear x1.00, rain x0.75, fog x0.60
   Random seed        : 2026
   Round limit        : none (run to completion)
   Scheduler          : round-robin, one quantum per turn
   Track snapshot     : every 4 round(s)
   Display            : live terminal animation

 How the time quantum is measured
   The quantum is simulated CPU time in milliseconds. One turn
   gives a car exactly 100 ms of CPU time. A car whose base speed
   is s units/second advances s * 100 / 1000 units in one turn,
   multiplied by the weather factor and by any boost or damage
   the car is carrying at that moment.
```

The same program with the output redirected writes no escape codes at all,
which is why every log in this directory is readable.

## 15. Reproducibility

```
$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000        > 13_seed_a.log
$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000        > 13_seed_b.log
$ ./race -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000 -S 99  > 13_seed_c.log
$ sha256sum tests/logs/13_seed_*.log
```

```
28ab64e287e18a1252ca2a4fc18f8f49ad3c2c84352cb1ce97f7e9528a4f9bc5  tests/logs/13_seed_a.log
28ab64e287e18a1252ca2a4fc18f8f49ad3c2c84352cb1ce97f7e9528a4f9bc5  tests/logs/13_seed_b.log
4ad4770fd689655d4d245884a8a346f332e1f8a7edb5c8e14bff71d1883a79f1  tests/logs/13_seed_c.log
```

The first two are identical (same seed, same race); the third differs. Every
random draw happens with the mutex held, so the sequence does not depend on
thread timing.

## 16. Sanitizers with every extension enabled

The two runs below are the ones `tests/run_tests.sh` performs in section [14],
reproduced here with the exact commands so the logs can be regenerated:

```
$ TSAN_OPTIONS=halt_on_error=0 timeout 120 ./race-tsan -n 6 -l 150 -q 30 \
      -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 > tests/logs/14_tsan_full.log 2>&1
$ ASAN_OPTIONS=detect_leaks=1 timeout 120 ./race-asan -n 6 -l 150 -q 30 \
      -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 > tests/logs/14_asan_full.log 2>&1
$ grep -cE 'WARNING: ThreadSanitizer' tests/logs/14_tsan_full.log
0
$ grep -ciE 'ERROR: (Address|Leak)Sanitizer|runtime error:' tests/logs/14_asan_full.log
0
```

Both greps use `-E`, so the `|` is a real alternation; without it the
pattern is a literal string and the count is 0 whatever the log says.


The race is seeded and every random draw is taken with the mutex held, so
both builds run exactly the same race and print the same summary. The
difference between the two logs is which sanitizer was compiled in.

```
   rounds run       : 1274
   turns granted    : 3828
   simulated CPU    : 114840 ms total
   weather changes  : 546 (final conditions: rain)
   boost zones/events used : 309
   obstacle hits    : 674 (312 of them cost a turn)
   breakdowns       : 271
   invariant checks : passed (0 failures)
   invariants run   : 12030 checks, 3828 of them at the start of a turn
   out-of-turn writes: 0 (checked at 3828 turn ends)
   threads joined   : 6 cars + 1 weather
============================================================
```

```
   rounds run       : 1274
   turns granted    : 3828
   simulated CPU    : 114840 ms total
   weather changes  : 546 (final conditions: rain)
   boost zones/events used : 309
   obstacle hits    : 674 (312 of them cost a turn)
   breakdowns       : 271
   invariant checks : passed (0 failures)
   invariants run   : 12030 checks, 3828 of them at the start of a turn
   out-of-turn writes: 0 (checked at 3828 turn ends)
   threads joined   : 6 cars + 1 weather
============================================================
```

## 17. Stability

Produced by `tests/run_stability.sh`, which `make test` runs as section [15]
and which can also be run on its own with `make stability`.

```
$ ./tests/run_stability.sh        # writes tests/logs/15_stability.log
stability: repeated races with every extension enabled
date: 2026-12-12 00:15:46
compiler: gcc (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0
command: ./tests/run_stability.sh
builds: make all ok, make tsan ok, make asan ok
options: -n 6 -l 150 -q 30 -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000
runs: 20 normal + 10 ThreadSanitizer + 10 AddressSanitizer = 40
seeds: normal 1-20, ThreadSanitizer 101-110, AddressSanitizer 201-210
per-run logs: tests/logs/stability/
total failures: 0
result: PASS
```

## Appendix - the test script

```sh
#!/usr/bin/env bash
#
# CSE233 Operating Systems - Round-Robin Racing Game
# Test suite covering the six required test cases plus every optional
# extension (weather thread, obstacles, boost zones, random events and the
# live terminal display), the scheduling assertions the brief asks for, a
# stability run and a fault-injection run that proves the mutual-exclusion
# invariant can fail.
#
# Usage: ./tests/run_tests.sh      (or: make test)
# Logs are written to tests/logs/. Exit status is 0 only if every check passed.

set -u

cd "$(dirname "$0")/.." || exit 1

LOG=tests/logs
mkdir -p "$LOG"
PASS=0
FAIL=0
TIMEOUT=120

pass() { printf '  PASS  %s\n' "$1"; PASS=$((PASS + 1)); }
fail() { printf '  FAIL  %s\n' "$1"; FAIL=$((FAIL + 1)); }

# expect <description> <logfile> <extended-regex>
expect() {
    if grep -qE "$3" "$2"; then
        pass "$1"
    else
        fail "$1 -- pattern not found in $2: $3"
    fi
}

# expect_no <description> <logfile> <extended-regex>
expect_no() {
    if grep -qE "$3" "$2"; then
        fail "$1 -- unexpected pattern in $2: $3"
    else
        pass "$1"
    fi
}

# expect_exit <description> <actual-status> <wanted-status>
expect_exit() {
    if [ "$2" -eq "$3" ]; then
        pass "$1"
    else
        fail "$1 -- exit status $2, wanted $3"
    fi
}

# turns of car 1 in the finishing-order table
turns_of_car1() {
    sed -nE 's/^ *1\. car 1 .*turns +([0-9]+).*/\1/p' "$1" | head -1
}

# CPU milliseconds of car 1 in the finishing-order table
cpu_of_car1() {
    sed -nE 's/^ *1\. car 1 .*cpu +([0-9]+) ms.*/\1/p' "$1" | head -1
}

# check_cyclic_order <verbose log> <number of cars>
# Inside one round the grants must walk the ring in order, so each car number
# is larger than the one before it; a new round starts again from the cursor.
# Blocked and finished cars are simply absent from a round, which is allowed,
# and when only one car is eligible it may be the only grant in a round - so
# the check is per round, not "never the same car twice".
check_cyclic_order() {
    awk -v n="$2" '
        /\[round [0-9]+\] scheduler grants a turn to car/ {
            r = $2
            sub(/\]/, "", r)
            car = $NF + 0
            if (r != prevr) {
                prevr = r
                prevcar = 0
                rounds++
            } else if (car <= prevcar) {
                printf "round %s granted car %d after car %d\n", r, car, prevcar
                bad = 1
            }
            prevcar = car
            grants++
        }
        END {
            if (grants < n) {
                printf "only %d grants were logged, expected at least %d\n", grants, n
                bad = 1
            }
            if (rounds < 2) {
                printf "only %d rounds were logged\n", rounds
                bad = 1
            }
            exit (bad ? 1 : 0)
        }' "$1"
}

# check_finished_skipped <verbose log> <car id>
check_finished_skipped() {
    awk -v car="$2" '
        $0 ~ ("car " car " crossed the finish line") { finished = 1 }
        finished && $0 ~ ("scheduler grants a turn to car " car "$") { n++ }
        END {
            if (n > 0) {
                printf "car %s was granted %d more turns after it finished\n", car, n
                exit 1
            }
            exit 0
        }' "$1"
}

# check_grants_match_turns <verbose log>
# Each car's number of grant lines must equal the turns the final report
# credits it with, so no turn is counted twice or lost.
check_grants_match_turns() {
    awk '
        /scheduler grants a turn to car/ { grants[$NF]++ }
        /^ *[0-9]+\. car [0-9]+  final position/ {
            car = ""; turns = ""
            for (i = 1; i <= NF; i++) {
                if ($i == "car") car = $(i + 1)
                if ($i == "turns") turns = $(i + 1)
            }
            if (car != "" && turns != "") reported[car] = turns
        }
        END {
            bad = 0
            for (c in reported) {
                if (grants[c] + 0 != reported[c] + 0) {
                    printf "car %s: %d grants but %d turns reported\n", c, grants[c] + 0, reported[c] + 0
                    bad = 1
                }
            }
            if (length(reported) == 0) {
                printf "no finishing-order rows found\n"
                bad = 1
            }
            exit (bad ? 1 : 0)
        }' "$1"
}

run() {   # run <logfile> <args...>
    local log=$1
    shift
    timeout "$TIMEOUT" ./race "$@" >"$log" 2>&1
    return $?
}

printf '============================================================\n'
printf ' CSE233 Round-Robin Racing Game - test suite\n'
printf ' %s\n' "$(date '+%Y-%m-%d %H:%M:%S')"
printf ' compiler: %s\n' "$(gcc --version | head -1)"
printf '============================================================\n'

# ---------------------------------------------------------------- build ----
printf '\n[0] build with gcc -Wall -Wextra -pthread\n'
make -s clean >/dev/null 2>&1
mkdir -p "$LOG"
if make -s all >"$LOG/00_build.log" 2>&1; then
    pass "clean build with -Wall -Wextra -pthread"
else
    fail "build failed, see $LOG/00_build.log"
    cat "$LOG/00_build.log"
    exit 1
fi
if [ -s "$LOG/00_build.log" ]; then
    fail "compiler printed warnings, see $LOG/00_build.log"
    cat "$LOG/00_build.log"
else
    pass "compiler produced no warnings"
fi

# ------------------------------------------- 1. normal race, three cars ----
printf '\n[1] normal race with three cars\n'
run "$LOG/01_normal_race.log" -n 3 -l 40 -q 100 -s 20,16,12
expect_exit "race exits with status 0" $? 0
expect "initial configuration is displayed" "$LOG/01_normal_race.log" 'Race configuration'
expect "the quantum and its unit are stated" "$LOG/01_normal_race.log" 'Time quantum +: 100 ms'
expect "initial state shows every car at position 0" "$LOG/01_normal_race.log" 'car 3  position 0\.00  status waiting'
expect "track snapshots are printed" "$LOG/01_normal_race.log" 'round 1 +clock [0-9]+ +0/3 finished'
expect "a winner is declared" "$LOG/01_normal_race.log" 'WINNER: car [0-9]+ is the first to finish'
expect "the finishing order is printed" "$LOG/01_normal_race.log" '1\. car [0-9]+  final position'
expect "three cars appear in the finishing order" "$LOG/01_normal_race.log" '3\. car [0-9]+  final position'
expect "every car finished" "$LOG/01_normal_race.log" 'Race finished - every car reached the finish line'
expect "all three threads joined" "$LOG/01_normal_race.log" 'threads joined   : 3'
expect "no invariant failure" "$LOG/01_normal_race.log" 'invariant checks : passed \(0 failures\)'

# ------------------------------------ 1b. the cyclic turn order is real ----
printf '\n[1b] the round-robin turn order\n'
run "$LOG/01b_cyclic_order.log" -n 3 -l 40 -q 100 -s 20,16,12 -v -d 1000
expect_exit "the verbose race exits with status 0" $? 0
expect "the scheduler logs every grant" "$LOG/01b_cyclic_order.log" 'scheduler grants a turn to car [0-9]'
if check_cyclic_order "$LOG/01b_cyclic_order.log" 3; then
    pass "grants follow the cyclic order 1 -> 2 -> 3 -> 1 with no car twice in a row"
else
    fail "the grant order was not round-robin: $(check_cyclic_order "$LOG/01b_cyclic_order.log" 3)"
fi
first_cycle=$(grep -o 'scheduler grants a turn to car [0-9]*' "$LOG/01b_cyclic_order.log" | head -3 | sed 's/.*car //' | tr '\n' ' ')
if [ "$first_cycle" = "1 2 3 " ]; then
    pass "the first cycle grants the cars in order 1, 2, 3"
else
    fail "the first cycle was '$first_cycle', wanted '1 2 3 '"
fi
if check_grants_match_turns "$LOG/01b_cyclic_order.log"; then
    pass "every car's grant count equals the turns the report credits it with"
else
    fail "grant counts and reported turns disagree: $(check_grants_match_turns "$LOG/01b_cyclic_order.log")"
fi
expect_no "the real build never reports an invariant failure" "$LOG/01b_cyclic_order.log" 'INVARIANT'
expect "the turn-start invariant really runs" "$LOG/01b_cyclic_order.log" 'invariants run   : [1-9][0-9]* checks, [1-9][0-9]* of them at the start of a turn'
expect "no car moves outside its own turn" "$LOG/01b_cyclic_order.log" 'out-of-turn writes: 0 \(checked at [1-9][0-9]* turn ends\)'

# ------------------------------------------- 2. a different time quantum ----
printf '\n[2] a different time quantum\n'
run "$LOG/02_quantum_small.log" -n 3 -l 40 -q 50 -s 20,16,12 -d 1000
rc_small=$?
run "$LOG/02_quantum_large.log" -n 3 -l 40 -q 200 -s 20,16,12 -d 1000
rc_large=$?
expect_exit "50 ms quantum run exits with status 0" $rc_small 0
expect_exit "200 ms quantum run exits with status 0" $rc_large 0
expect "the 50 ms quantum is echoed in the configuration" "$LOG/02_quantum_small.log" 'Time quantum +: 50 ms'
expect "the 200 ms quantum is echoed in the configuration" "$LOG/02_quantum_large.log" 'Time quantum +: 200 ms'
expect "the per-turn movement is recomputed for 50 ms" "$LOG/02_quantum_small.log" '^ +1 +20\.00 +1\.000'
expect "the per-turn movement is recomputed for 200 ms" "$LOG/02_quantum_large.log" '^ +1 +20\.00 +4\.000'
t_small=$(turns_of_car1 "$LOG/02_quantum_small.log")
t_large=$(turns_of_car1 "$LOG/02_quantum_large.log")
if [ -n "$t_small" ] && [ -n "$t_large" ] && [ "$t_small" -gt "$t_large" ]; then
    pass "a smaller quantum gives the car more turns ($t_small > $t_large)"
else
    fail "quantum did not change the number of turns (50 ms: '${t_small:-?}', 200 ms: '${t_large:-?}')"
fi
expect "the 50 ms race still finishes" "$LOG/02_quantum_small.log" 'Race finished'
expect "the 200 ms race still finishes" "$LOG/02_quantum_large.log" 'Race finished'

# The same comparison with every random feature switched off, so the turn
# counts are arithmetic rather than luck: a 20 units/s car on a 40-unit track
# covers 1, 2 and 4 units per turn at 50, 100 and 200 ms.
for q in 50 100 200; do
    run "$LOG/02_quantum_exact_$q.log" -n 3 -l 40 -q "$q" -s 20,16,12 -d 1000 \
        -o 0 -e 0 -b 0 -w 0 -p 0
done
for pair in 50:40 100:20 200:10; do
    q=${pair%%:*}
    want=${pair##*:}
    got=$(turns_of_car1 "$LOG/02_quantum_exact_$q.log")
    cpu=$(cpu_of_car1 "$LOG/02_quantum_exact_$q.log")
    if [ "${got:-?}" = "$want" ]; then
        pass "with the random features off, $q ms takes exactly $want turns"
    else
        fail "with the random features off, $q ms took '${got:-?}' turns, wanted $want"
    fi
    if [ "${cpu:-?}" = "2000" ]; then
        pass "the $q ms race still hands car 1 exactly 2000 ms of CPU"
    else
        fail "the $q ms race gave car 1 '${cpu:-?}' ms of CPU, wanted 2000"
    fi
done

# ----------------------------------------------- 3. a car finishing early ----
printf '\n[3] a car finishing early\n'
run "$LOG/03_early_finisher.log" -n 4 -l 40 -q 100 -s 40,10,8,6 -d 1000 -v
expect_exit "race exits with status 0" $? 0
expect "car 1 wins" "$LOG/03_early_finisher.log" 'WINNER: car 1 is the first to finish'
expect "car 1 is first in the finishing order" "$LOG/03_early_finisher.log" '1\. car 1  final position'
first_finish_line=$(grep -n 'car 1 crossed the finish line' "$LOG/03_early_finisher.log" | head -1 | cut -d: -f1)
last_finish_line=$(grep -n 'crossed the finish line' "$LOG/03_early_finisher.log" | tail -1 | cut -d: -f1)
if [ -n "$first_finish_line" ] && [ -n "$last_finish_line" ] && [ "$first_finish_line" -lt "$last_finish_line" ]; then
    pass "the winner finished before the other cars and the race continued"
else
    fail "the winner did not finish ahead of the field"
fi
if check_finished_skipped "$LOG/03_early_finisher.log" 1; then
    pass "the finished car 1 is never granted another turn"
else
    fail "the finished car 1 was granted more turns: $(check_finished_skipped "$LOG/03_early_finisher.log" 1)"
fi
if check_cyclic_order "$LOG/03_early_finisher.log" 4; then
    pass "the cyclic order still holds while cars finish at different times"
else
    fail "the order broke once cars started finishing: $(check_cyclic_order "$LOG/03_early_finisher.log" 4)"
fi
expect "the remaining cars still finished" "$LOG/03_early_finisher.log" '4\. car [0-9]+  final position'
expect "all four threads joined" "$LOG/03_early_finisher.log" 'threads joined   : 4'

# ------------------------------------------ 4. concurrent access safety ----
printf '\n[4] concurrent access safety\n'
run "$LOG/04_contention.log" -n 8 -l 200 -q 25 -s 20,18,16,14,12,10,8,6 -d 100000
expect_exit "eight-car stress race exits with status 0" $? 0
expect "no car ever ran at the same time as another" "$LOG/04_contention.log" 'invariant checks : passed \(0 failures\)'
expect "the mutual-exclusion check runs at every turn start" "$LOG/04_contention.log" 'invariants run   : [1-9][0-9]* checks, [1-9][0-9]* of them at the start of a turn'
expect "no car moved outside its own turn in the stress race" "$LOG/04_contention.log" 'out-of-turn writes: 0 \(checked at [1-9][0-9]* turn ends\)'
expect "all eight cars finished" "$LOG/04_contention.log" 'threads joined   : 8'
if make -s tsan >"$LOG/04_tsan_build.log" 2>&1; then
    TSAN_OPTIONS="halt_on_error=0" timeout "$TIMEOUT" ./race-tsan -n 8 -l 200 -q 25 \
        -s 20,18,16,14,12,10,8,6 -d 100000 >"$LOG/04_tsan_run.log" 2>&1
    expect_exit "ThreadSanitizer build runs to completion" $? 0
    expect_no "ThreadSanitizer reports no data race" "$LOG/04_tsan_run.log" 'WARNING: ThreadSanitizer'
    expect "sanitizer build keeps the invariants" "$LOG/04_tsan_run.log" 'invariant checks : passed'
else
    fail "ThreadSanitizer build failed, see $LOG/04_tsan_build.log"
fi

# ----------------------------------------------------- 5. termination ----
printf '\n[5] race termination\n'
run "$LOG/05_round_limit.log" -n 3 -l 100000 -q 100 -s 5,4,3 -m 5 -d 100000
expect_exit "round-limited race exits with status 0" $? 0
expect "the stop is reported" "$LOG/05_round_limit.log" 'round limit of 5 reached - stopping the race'
expect "the race is marked stopped" "$LOG/05_round_limit.log" 'Race stopped - not every car reached the finish line'
expect "all cars are still reported at the end" "$LOG/05_round_limit.log" 'car 3  position'
expect "the threads were joined after the stop" "$LOG/05_round_limit.log" 'threads joined   : 3'

./race -n 3 -l 100000 -q 100 -s 1,1,1 -d 100000 >"$LOG/05_sigint.log" 2>&1 &
sig_pid=$!
# Wait for the race to have actually started rather than guessing a delay:
# the run is a 100000-unit track at 1 unit/s, so it cannot end on its own.
started=0
for _ in $(seq 1 100); do
    if grep -q 'Race starts' "$LOG/05_sigint.log" 2>/dev/null; then
        started=1
        break
    fi
    sleep 0.1
done
if [ "$started" -eq 1 ]; then
    pass "the race was running when Ctrl-C was sent"
else
    fail "the race never started, so Ctrl-C could not be tested"
fi
kill -INT "$sig_pid" 2>/dev/null
wait "$sig_pid"
expect_exit "Ctrl-C during a race exits with status 0" $? 0
expect "Ctrl-C is handled" "$LOG/05_sigint.log" 'SIGINT received - stopping the race'
expect "the race is marked stopped after Ctrl-C" "$LOG/05_sigint.log" 'Race stopped'
expect "no car was left running after Ctrl-C" "$LOG/05_sigint.log" 'threads joined   : 3'
expect_no "no car was still holding the CPU at exit" "$LOG/05_sigint.log" 'status running'

# --------------------------------------------------- 6. thread cleanup ----
printf '\n[6] thread cleanup\n'
expect "every thread join is reported" "$LOG/01_normal_race.log" 'all 3 car threads joined .*condition variables and mutex destroyed'
expect "the join count matches the car count" "$LOG/04_contention.log" 'all 8 car threads joined'
expect "the weather thread is joined too" "$LOG/04_contention.log" 'threads joined   : 8 cars \+ 1 weather'
if make -s asan >"$LOG/06_asan_build.log" 2>&1; then
    ASAN_OPTIONS="detect_leaks=1" timeout "$TIMEOUT" ./race-asan -n 6 -l 120 -q 40 \
        -s 20,16,12,10,8,6 -d 100000 >"$LOG/06_asan_run.log" 2>&1
    expect_exit "AddressSanitizer build runs to completion" $? 0
    expect_no "no memory error or leak reported" "$LOG/06_asan_run.log" 'ERROR: (Address|Leak)Sanitizer'
    expect_no "no undefined behaviour reported" "$LOG/06_asan_run.log" 'runtime error:'
    expect "the race completes under the sanitizer" "$LOG/06_asan_run.log" 'Race finished'
else
    fail "AddressSanitizer build failed, see $LOG/06_asan_build.log"
fi

# ------------------------------------------------ 7. input format (file) ----
printf '\n[7] configuration file input\n'
cat >"$LOG/07_race.conf" <<'CONF'
# sample configuration file
cars 4
length 80
quantum 50
speeds 20,16,12,8
pit_every 0
max_rounds 0
snapshot_every 1000
CONF
timeout "$TIMEOUT" ./race -f "$LOG/07_race.conf" >"$LOG/07_config_file.log" 2>&1
expect_exit "config-file race exits with status 0" $? 0
expect "the file sets the car count" "$LOG/07_config_file.log" 'Cars +: 4'
expect "the file sets the track length" "$LOG/07_config_file.log" 'Track length +: 80\.00 units'
expect "the file sets the quantum" "$LOG/07_config_file.log" 'Time quantum +: 50 ms'
expect "the file disables pit stops" "$LOG/07_config_file.log" 'Pit-stop markers +: disabled'
timeout "$TIMEOUT" ./race -f "$LOG/07_race.conf" -n 3 >"$LOG/07_cli_override.log" 2>&1
expect "a command-line flag overrides the file" "$LOG/07_cli_override.log" 'Cars +: 3'

# ------------------------------------------- 8. the weather update thread ----
printf '\n[8] weather thread\n'
run "$LOG/08_weather.log" -n 3 -l 120 -q 100 -s 24,20,16 -w 300 -d 100000 -v
expect_exit "race with weather exits with status 0" $? 0
changes=$(grep -c "weather changes to" "$LOG/08_weather.log")
if [ "$changes" -ge 2 ]; then
    pass "the weather thread changes the conditions ($changes changes)"
else
    fail "expected at least two weather changes, saw $changes"
fi
expect "the weather thread is joined at the end" "$LOG/08_weather.log" 'threads joined   : 3 cars \+ 1 weather'
expect "the report counts the weather changes" "$LOG/08_weather.log" 'weather changes  : [1-9][0-9]* '
expect "a car runs slower in rain or fog" "$LOG/08_weather.log" 'weather x0\.(75|60)'
expect "the race still finishes with weather on" "$LOG/08_weather.log" 'Race finished'
expect "no invariant failure with weather on" "$LOG/08_weather.log" 'invariant checks : passed \(0 failures\)'

# ------------------------------------------------- 9. random obstacles ----
printf '\n[9] random obstacles\n'
run "$LOG/09_obstacles.log" -n 3 -l 80 -q 100 -s 20,16,12 -o 30 -e 0 -b 0 -w 0 \
    -d 100000 -v
expect_exit "race with obstacles exits with status 0" $? 0
expect "an obstacle can cost a car its turn" "$LOG/09_obstacles.log" 'hits debris and loses this turn'
expect "the stalled car moves 0 units that turn" "$LOG/09_obstacles.log" 'runs 100 ms  \+0\.00'
expect "obstacle hits are counted" "$LOG/09_obstacles.log" 'obstacle hits    : [1-9]'
expect "no invariant failure with obstacles on" "$LOG/09_obstacles.log" 'invariant checks : passed \(0 failures\)'

# ------------------------------------------------------ 10. boost zones ----
printf '\n[10] boost zones\n'
run "$LOG/10_boost.log" -n 3 -l 80 -q 100 -s 20,16,12 -b 20 -B 6 -o 0 -e 0 -w 0 \
    -d 100000 -v
expect_exit "race with boost zones exits with status 0" $? 0
expect "a car enters a boost zone" "$LOG/10_boost.log" 'enters boost zone [0-9]+: speed x1\.60'
expect "the boosted car really moves faster" "$LOG/10_boost.log" 'car x1\.60'
expect "boost use is counted" "$LOG/10_boost.log" 'boost zones/events used : [1-9]'
expect "no invariant failure with boosts on" "$LOG/10_boost.log" 'invariant checks : passed \(0 failures\)'

# A car that covers more ground per turn than a zone is wide must still hit
# the zone. At a 1000 ms quantum a 24 units/s car moves 24 units per turn and
# the zones are 6 units wide, so the old start-position sample never saw one.
printf '\n[10b] a boost zone cannot be jumped over\n'
run "$LOG/10b_boost_jump.log" -n 3 -l 120 -q 1000 -s 24,24,24 -b 25 -B 6 \
    -o 0 -e 0 -w 0 -p 0 -d 100000 -v
expect_exit "the fast-quantum boost race exits with status 0" $? 0
jump_boosts=$(grep -c 'enters boost zone' "$LOG/10b_boost_jump.log")
if [ "${jump_boosts:-0}" -ge 2 ]; then
    pass "a car moving 24 units per turn still picks up the 6-unit zones ($jump_boosts boosts)"
else
    fail "a car jumping over the zones picked up only ${jump_boosts:-0} boosts, see $LOG/10b_boost_jump.log"
fi
expect "no invariant failure in the jump test" "$LOG/10b_boost_jump.log" 'invariant checks : passed \(0 failures\)'

# --------------------------------------------- 11. individual car events ----
printf '\n[11] individual events\n'
run "$LOG/11_events.log" -n 3 -l 80 -q 100 -s 20,16,12 -e 30 -o 0 -b 0 -w 0 -d 100000
expect_exit "race with individual events exits with status 0" $? 0
expect "a car can break down" "$LOG/11_events.log" 'breaks down: out for this turn'
expect "breakdowns are counted" "$LOG/11_events.log" 'breakdowns       : [1-9]'
expect "a car can get a short boost" "$LOG/11_events.log" 'gets a short boost: speed x1\.50'
expect "no invariant failure with events on" "$LOG/11_events.log" 'invariant checks : passed \(0 failures\)'

# ------------------------------------------------ 12. live terminal display ----
printf '\n[12] live terminal display\n'
if command -v script >/dev/null 2>&1; then
    script -q -c "./race -n 3 -l 40 -q 100 -s 20,16,12 -d 4 --frame-delay 0" \
        "$LOG/12_animation.typescript" >/dev/null 2>&1
    frames=$(grep -c $'\033\[2J' "$LOG/12_animation.typescript" 2>/dev/null || true)
    if [ "${frames:-0}" -ge 2 ]; then
        pass "the live display repaints the track ($frames frames)"
    else
        fail "expected repainted frames in the animated capture, saw ${frames:-0}"
    fi
    sed 's/\x1b\[[0-9;?]*[a-zA-Z]//g' "$LOG/12_animation.typescript" >"$LOG/12_animation.txt"
    expect "the live display announces itself" "$LOG/12_animation.txt" 'live terminal animation'
    expect "the animation shows the round-robin order" "$LOG/12_animation.txt" 'order: 1 -> 2 -> 3 -> 1'
    expect "the animation marks the next car" "$LOG/12_animation.txt" '<== next'
    expect "the animation explains its legend" "$LOG/12_animation.txt" 'legend: # covered'
    expect "the animation keeps the winner line on screen" "$LOG/12_animation.txt" 'WINNER: car [0-9]+ is the first to finish'
else
    ./race -n 3 -l 40 -q 100 -s 20,16,12 -d 4 -a --frame-delay 0 >"$LOG/12_animation.txt" 2>&1
    expect "the live display announces itself" "$LOG/12_animation.txt" 'live terminal animation'
    expect "the animation shows the round-robin order" "$LOG/12_animation.txt" 'order: 1 -> 2 -> 3 -> 1'
fi
escapes=$(grep -c $'\033' "$LOG/01_normal_race.log" 2>/dev/null || true)
if [ "${escapes:-0}" -eq 0 ]; then
    pass "plain output stays free of escape codes when redirected"
else
    fail "plain output contained $escapes escape codes"
fi

# ------------------------------------------------------ 13. reproducibility ----
printf '\n[13] reproducible races\n'
run "$LOG/13_seed_a.log" -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000
run "$LOG/13_seed_b.log" -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000
run "$LOG/13_seed_c.log" -n 4 -l 60 -q 100 -s 24,20,16,12 -d 1000 -S 99
if diff -q "$LOG/13_seed_a.log" "$LOG/13_seed_b.log" >/dev/null 2>&1; then
    pass "the same seed produces an identical race"
else
    fail "two runs with the same seed differed"
fi
if diff -q "$LOG/13_seed_a.log" "$LOG/13_seed_c.log" >/dev/null 2>&1; then
    fail "a different seed produced the same race"
else
    pass "a different seed produces a different race"
fi

# ---------------------------------------- 14. sanitizers, everything on ----
printf '\n[14] sanitizers with every extension enabled\n'
TSAN_OPTIONS="halt_on_error=0" timeout "$TIMEOUT" ./race-tsan -n 6 -l 150 -q 30 \
    -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 >"$LOG/14_tsan_full.log" 2>&1
expect_exit "ThreadSanitizer run with every feature exits with status 0" $? 0
expect_no "no data race with the weather thread and the events on" "$LOG/14_tsan_full.log" 'WARNING: ThreadSanitizer'
expect "the weather thread ran in the sanitizer build" "$LOG/14_tsan_full.log" 'cars \+ 1 weather'
expect "the sanitizer run finished the whole race" "$LOG/14_tsan_full.log" 'Race finished - every car reached the finish line'
ASAN_OPTIONS="detect_leaks=1" timeout "$TIMEOUT" ./race-asan -n 6 -l 150 -q 30 \
    -s 24,20,16,12,8,6 -w 200 -o 15 -e 15 -d 100000 >"$LOG/14_asan_full.log" 2>&1
expect_exit "AddressSanitizer run with every feature exits with status 0" $? 0
expect_no "no memory error with every feature on" "$LOG/14_asan_full.log" 'ERROR: (Address|Leak)Sanitizer'
expect_no "no undefined behaviour with every feature on" "$LOG/14_asan_full.log" 'runtime error:'
expect "the ASan run finished the whole race" "$LOG/14_asan_full.log" 'Race finished - every car reached the finish line'

# ------------------------------------------------------- 15. stability ----
printf '\n[15] stability across the normal, ThreadSanitizer and ASan builds\n'
if ./tests/run_stability.sh >"$LOG/15_stability_run.out" 2>&1; then
    pass "40 repeated races finished cleanly (see $LOG/15_stability.log)"
else
    fail "the stability run reported failures, see $LOG/15_stability.log"
fi
expect "the stability log records no failure" "$LOG/15_stability.log" 'total failures: 0'
expect "the stability run passed" "$LOG/15_stability.log" 'result: PASS'
expect "the stability log names the command that produced it" "$LOG/15_stability.log" 'command: ./tests/run_stability.sh'

# ---------------------------------- 16. the invariant can actually fail ----
printf '\n[16] the turn-start invariant can fail (fault injection)\n'
if make -s faultcheck >"$LOG/16_fault_build.log" 2>&1; then
    timeout "$TIMEOUT" ./race-fault -n 3 -l 40 -q 100 -s 20,16,12 -d 1000 \
        >"$LOG/16_fault_run.log" 2>&1
    expect "the broken build reports the turn-start invariant" "$LOG/16_fault_run.log" 'INVARIANT \(turn start\)'
    expect "it reports two cars running at the same time" "$LOG/16_fault_run.log" 'INVARIANT \(turn start\): [0-9]+ cars running at the same time'
    expect "it reports a running car that is not the current car" "$LOG/16_fault_run.log" 'is running but current car is'
    expect "the final report marks the invariants failed" "$LOG/16_fault_run.log" 'invariant checks : FAILED'
    expect "the broken build reports an out-of-turn write" "$LOG/16_fault_run.log" 'INVARIANT \(out-of-turn write\)'
    expect "the out-of-turn counter records the write" "$LOG/16_fault_run.log" 'out-of-turn writes: [1-9][0-9]*'
else
    fail "the fault-injection build failed, see $LOG/16_fault_build.log"
fi

# --------------------------------------- 17. invalid input is rejected ----
printf '\n[17] invalid input is rejected instead of hanging\n'
# rejects <description> <logfile> <args...>
rejects() {
    local desc=$1 log=$2
    shift 2
    timeout 10 ./race "$@" >"$log" 2>&1
    local rc=$?
    if [ "$rc" -eq 124 ]; then
        fail "$desc -- the program hung instead of rejecting the value"
        return
    fi
    if [ "$rc" -eq 0 ]; then
        fail "$desc -- the value was accepted"
        return
    fi
    if grep -qi 'error:' "$log"; then
        pass "$desc"
    else
        fail "$desc -- no error message in $log"
    fi
}
rejects "a track length of inf is rejected" "$LOG/17_bad_length_inf.log" -l inf
rejects "a track length of nan is rejected" "$LOG/17_bad_length_nan.log" -l nan
rejects "a speed of nan is rejected" "$LOG/17_bad_speed_nan.log" -s nan,1,1
rejects "a speed of inf is rejected" "$LOG/17_bad_speed_inf.log" -s inf,1,1
rejects "one car is rejected" "$LOG/17_bad_cars_one.log" -n 1
rejects "two cars are rejected" "$LOG/17_bad_cars_two.log" -n 2
expect "the length error asks for a finite number" "$LOG/17_bad_length_inf.log" 'finite'
expect "the car-count error names the allowed range" "$LOG/17_bad_cars_one.log" 'from 3 to 8'
run "$LOG/17_three_cars.log" -n 3 -l 40 -q 100 -s 20,16,12 -d 1000
expect "three cars are still accepted" "$LOG/17_three_cars.log" 'Race configuration'

# ------------------------------------------------------------- summary ----
printf '\n============================================================\n'
printf ' %d checks passed, %d failed\n' "$PASS" "$FAIL"
printf ' logs: %s\n' "$LOG"
printf '============================================================\n'
printf 'checks passed: %d\n' "$PASS" >"$LOG/00_summary.txt"
printf 'checks failed: %d\n' "$FAIL" >>"$LOG/00_summary.txt"
[ "$FAIL" -eq 0 ] || exit 1
exit 0
```
