# Round-Robin Racing Game - Design Report

CSE233 Operating Systems - Alamein International University

## 1. Overview

This project simulates a race between multiple cars on a shared track using
POSIX threads (`pthread`) in C. Each car runs as its own thread, and the main
thread acts as the Round-Robin scheduler. A car is only allowed to move when
the scheduler grants it a time quantum, which models how a CPU scheduler shares
time slices between threads.

We also implemented the optional bonus features: a separate weather thread
(`clear`, `rain`, `fog`), random obstacles, boost zones, individual car events
(breakdowns and short boosts), and a live terminal animation.

The race ends when every car reaches the finish line, when the optional round
limit is reached, or when the user presses `Ctrl-C`. In every case, all threads
are joined and all mutexes and condition variables are destroyed before exiting.

## 2. Design

```
                    shared race data (g_mutex)
  +---------------------------------------------------------------+
  |  g_cars[]: position, status, turns, speed_factor, ...         |
  |  g_weather, g_weather_seq, g_race_clock_ms, g_current_car     |
  +---------------------------------------------------------------+
        ^              ^                    ^                ^
        |              |                    |                |
  +-----------+  +-----------+        +-----------+   +----------------+
  | car 1     |  | car 2     |  ...   | car N     |   | weather thread |
  | turn_cv[0]|  | turn_cv[1]|        | turn_cv[N]|   | request_cv     |
  +-----------+  +-----------+        +-----------+   +----------------+
        ^              ^                    ^                ^
        |  grant       |                    |   request /    |
        |              |                    |   done         |
  +---------------------------------------------------------------+
  |  main thread (Round-Robin scheduler)                          |
  |  grants one quantum to each eligible car, waits for turn end, |
  |  updates the clock, requests weather updates when due         |
  +---------------------------------------------------------------+
```

A single mutex (`g_mutex`) protects all shared race data. Since only one car
should be running at any moment, using one mutex matches the problem directly
and avoids lock-ordering issues or deadlocks. It also keeps random draws from
the cars and weather thread in one order so a seed always produces the same
race.

## 3. Thread Responsibilities

| Thread | Responsibility |
| --- | --- |
| Main thread (scheduler) | Loops through cars in cyclic order (`1 -> 2 -> ... -> N -> 1`), skips `finished` and `blocked` cars, grants one quantum, waits on `g_done_cv`, advances `g_race_clock_ms`, asks the weather thread for an update when due, draws the track, stops on finish/limit/`Ctrl-C`, joins all threads, and destroys sync objects. |
| Car thread `i` | Blocks on `g_turn_cv[slot]` until its turn is active. During its turn it checks obstacles/events/boost zones, updates its own position, turns, CPU time, and status (`waiting`, `finished`, or `blocked`), then clears `g_turn_active` and signals `g_done_cv`. |
| Weather thread | Waits on `g_weather_request_cv` for a request from the scheduler, picks a new weather condition (different from the current one), updates `g_weather` and `g_next_weather_ms`, and broadcasts `g_weather_done_cv`. |
| `SIGINT` handler | Only sets `volatile sig_atomic_t g_interrupted = 1`. The scheduler checks it between turns and stops cleanly. |

## 4. Round-Robin Scheduling Algorithm

```
round = 1
while race is running:
    if interrupted or round > max_rounds -> stop
    if all cars finished                 -> finish
    unblock cars whose pit stop / breakdown round has passed
    draw track snapshot (if due)
    for idx = 0 .. g_num_cars - 1:
        if g_cars[idx].status != CAR_WAITING: continue
        g_current_car = g_cars[idx].id
        g_turn_active = 1
        g_cars[idx].status = CAR_RUNNING
        signal(g_turn_cv[idx])
        while g_turn_active and race is running:
            wait(g_done_cv)
        g_current_car = -1
        g_turn_active = 0
        g_race_clock_ms += g_quantum_ms
        check invariants
        if weather update is due:
            request weather update and wait on g_weather_done_cv
    round++
```

- **Cyclic order:** Slots are visited in index order every round (`1 -> 2 -> ... -> N -> 1`).
- **Skipping finished/blocked cars:** Cars marked `CAR_FINISHED` are never scheduled again. Cars marked `CAR_BLOCKED` (pit stop or breakdown) are skipped for one full round and restored to `CAR_WAITING` at the start of the following round.
- **No busy waiting:** Every wait uses `pthread_cond_wait` inside a `while` loop that re-checks its predicate, so there are no spin loops and spurious or early wake-ups are handled safely. The only `nanosleep` is the optional animation pause between frames with the mutex unlocked.

### Turn and weather handshakes

- **Turn start/end:** The scheduler sets `g_current_car`, `g_turn_active = 1`, and `status = CAR_RUNNING`, then signals `g_turn_cv[slot]` and waits on `g_done_cv`. The car wakes up, runs one quantum, updates its status, sets `g_turn_active = 0`, and signals `g_done_cv`.
- **Weather update:** When `g_race_clock_ms >= g_next_weather_ms`, the scheduler sets `g_weather_request = 1`, signals `g_weather_request_cv`, and waits on `g_weather_done_cv`. The weather thread picks a new condition, updates `g_weather`, and broadcasts `g_weather_done_cv`. Cars read the new weather at the start of their next turn under `g_mutex`. This keeps updates between turns (never mid-turn) and makes seeded races reproducible.

## 5. Time Quantum Measurement

The time quantum is measured in **milliseconds of simulated CPU time** (default
`100 ms`). Each turn advances a car by:

```
delta = base_speed * quantum / 1000 * weather_factor * car_factor
```

where `weather_factor` is `1.00` (clear), `0.75` (rain), or `0.60` (fog), and
`car_factor` is the car's current boost or slowdown multiplier (`1.00` normally).
The program prints this rule and each car's base movement per turn before the
race begins. Changing the quantum changes how finely turns are sliced without
changing a car's speed per second.

## 6. Car Status Model

| Status | Meaning | Set by | Scheduler action |
| --- | --- | --- | --- |
| `waiting` | Ready for a turn in this round | Initialized by `main`, or car at turn end, or scheduler on unblock | Eligible to run |
| `running` | Currently holds the time quantum | Scheduler when granting turn | Only this car may move |
| `finished` | Crossed the finish line | Car inside its final turn | Skipped permanently |
| `blocked` | Pit stop or breakdown for one round | Car when hitting pit marker or breaking down | Skipped for one round |

## 7. Random Events & Boost Zones

All RNG calls (`rng_next()`) run under `g_mutex`:

- **Obstacle (stall):** Loses the current turn (moves `0` units). Chance scales with weather (`rain x1.5`, `fog x1.2`).
- **Obstacle (damage):** Moves at `x0.50` for `slow_turns` turns.
- **Breakdown:** Moves `0` units and becomes `blocked` for the next round.
- **Short boost:** Moves at `x1.50` for `boost_turns` turns.
- **Boost zone:** Checked across the whole segment `[from, to]` a car covers in a turn (`zone_on_path`), so a large quantum cannot skip over a zone. Grants `x1.60` for `boost_turns` turns.

## 8. Shared Variables and Protection

Every variable below is accessed **only while holding `g_mutex`**:

### Race state

| Variable | Type | Written by | Read by |
| --- | --- | --- | --- |
| `g_cars[i].position` | `double` | Car `i` (own turn only) | Scheduler (display, checks) |
| `g_cars[i].status` | `car_status_t` | Scheduler (grant, unblock) and car `i` (turn end) | Both |
| `g_cars[i].turns`, `.cpu_ms` | `long` | Car `i` (own turn) | Scheduler (display, report) |
| `g_cars[i].finish_order` | `int` | Car `i` (at finish line) | Scheduler (report) |
| `g_cars[i].unblock_round`, `.next_pit` | `int`, `double` | Car `i` (when blocked/pitting); scheduler (on release) | Both |
| `g_current_car` | `int` | Scheduler | Cars (turn predicate) |
| `g_turn_active` | `int` | Scheduler (grant), car (turn end) | Both |
| `g_round`, `g_rounds_started` | `int` | Scheduler | Cars (unblock/verbose), scheduler |
| `g_finish_count` | `int` | Car (at finish line) | Scheduler |
| `g_state` | `race_state_t` | Scheduler; car/weather on `pthread_cond_wait` failure | Both workers |
| `g_grants` | `long` | Car (per turn) | Scheduler (report) |
| `g_shadow_pos[]`, `g_turn_start_pos[]` | `double` | Scheduler and active car (invariant checks) | Same |
| `g_inv_failures` | `long` | Scheduler, car threads, and weather thread (invariant checks) | Scheduler (report) |
| `g_overturn_checks`, `g_overturn_writes` | `long` | Active car (end-of-turn check) | Scheduler (report) |

### Per-car event state

| Variable | Type | Written by | Read by |
| --- | --- | --- | --- |
| `g_cars[i].speed_factor` | `double` | Car `i` | Car `i`, scheduler (display) |
| `g_cars[i].factor_turns_left` | `int` | Car `i` | Car `i`, scheduler (display) |
| `g_cars[i].factor_kind` | `int` | Car `i` | Car `i`, scheduler (display) |
| `g_cars[i].boost_zone_used` | `int` | Car `i` | Car `i` |
| `g_cars[i].stalls`, `.obstacles`, `.boosts`, `.breakdowns` | `long` | Car `i` | Scheduler (report) |

### Weather state

| Variable | Type | Written by | Read by |
| --- | --- | --- | --- |
| `g_weather` | `weather_t` | Weather thread | Cars, scheduler |
| `g_weather_seq`, `g_weather_changes` | `unsigned`, `int` | Weather thread | Scheduler, invariant checks |
| `g_next_weather_ms` | `long` | Weather thread | Scheduler |
| `g_weather_request` | `int` | Scheduler (set), weather thread (clear) | Weather thread |
| `g_weather_done` | `int` | Weather thread | Scheduler |
| `g_race_clock_ms` | `long` | Scheduler | Weather thread, display |
| `g_weather_started` | `int` | `main` before race starts | Scheduler |

### Counters, RNG, and display

| Variable | Type | Written by | Read by |
| --- | --- | --- | --- |
| `g_obstacle_count`, `g_boost_count`, `g_breakdown_count`, `g_stall_count` | `long` | Cars (own turn) | Scheduler (report) |
| `g_rng_state` | `unsigned long long` | Cars and weather thread (with `g_mutex`) | Same |
| `g_event_ring`, `g_event_head`, `g_event_total` | `char[4][200]`, `int`, `int` | Any thread via `announce()` | Scheduler (display) |
| `g_winner_line` | `char[200]` | First finishing car | Scheduler (display) |
| `g_inv_checks`, `g_inv_checks_turn_start` | `long` | Any thread in `check_invariants()` | Scheduler (report) |

### Read-only after startup / unlocked

- Configuration fields (`g_num_cars`, `g_track`, `g_quantum_ms`, `g_pit_every`, `g_max_rounds`, `g_snap_every`, `g_verbose`, `g_obstacle_pct`, `g_event_pct`, `g_boost_every`, `g_boost_width`, `g_boost_turns`, `g_slow_turns`, `g_seed`, `g_weather_period_ms`, `g_animate`, `g_frame_delay_ms`) and per-car constants (`id`, `slot`, `speed`) are initialized before threads are created and never modified afterward.
- `g_interrupted` is `volatile sig_atomic_t`, written only by the `SIGINT` handler and read by the scheduler between turns.

### Condition variables

| Object | Purpose |
| --- | --- |
| `g_turn_cv[i]` | Wakes only car `i` when the scheduler grants its turn |
| `g_done_cv` | Wakes the scheduler when the active car finishes its turn |
| `g_weather_request_cv` | Wakes the weather thread when a weather update is due |
| `g_weather_done_cv` | Wakes the scheduler after the weather update is written |

## 9. Synchronization & Correctness

- **Mutual exclusion:** Only one car has `status == CAR_RUNNING` and matches `g_current_car` at any time. `check_invariants("turn start")` verifies this at the start of every turn.
- **No out-of-turn writes:** `snapshot_turn_start()` records all positions before a turn, and `check_only_active_car_moved()` checks at turn end that no other car moved.
- **No lost wake-ups / deadlocks:** Every `pthread_cond_wait` is inside a `while` loop testing its condition under `g_mutex`, and there is only one mutex.
- **Safe shutdown:** On completion, round limit, or `Ctrl-C`, the scheduler sets `g_state = RACE_STOPPED` (or `RACE_FINISHED`), broadcasts all condition variables, joins every started thread, and destroys all condition variables and the mutex.

## 10. Display

The track is drawn by the scheduler at the start of a round (never mid-turn).
It shows the round number, simulated clock, cyclic order (`1 -> 2 -> 3 -> 1 ...`),
`next turn:` marker (`<== next`), weather, each car's progress bar (with `~`
boost zones and `|` pit markers), status, turns, CPU time, and recent events.
Live ANSI animation turns on automatically in a terminal and falls back to plain
text when redirected to a file.

## 11. Test Results

All results below are from `tests/run_tests.sh` (137 checks) with logs saved in
`tests/logs/` and summarized in `tests/EVIDENCE.md`.

| # | Case | Result |
| --- | --- | --- |
| 1 | Normal race (3 cars) | Winner declared, finishing order 1-2-3, all threads joined |
| 1b | Cyclic turn order | With `-v`, every round follows `1 -> 2 -> 3 -> 1` with no duplicate grants |
| 2 | Different time quantum | With random features off, car 1 takes 40 turns at 50 ms, 20 at 100 ms, 10 at 200 ms (2000 ms CPU each) |
| 3 | Car finishes early | Fast car wins, remaining cars finish, winner gets no more turns |
| 4 | Simultaneous access | Eight cars, 1871 rounds, 7765 turns, 0 invariant failures, 0 out-of-turn writes; clean under TSan |
| 5 | Race termination | Round limit and `Ctrl-C` stop cleanly, join all threads, exit 0 |
| 6 | Thread cleanup | All threads joined, mutex/condvars destroyed; clean under ASan/UBSan |
| 7 | Config file | Keys load properly and CLI flags override file values |
| 8 | Weather thread | Multiple changes, weather thread joined, turns use `x0.75` and `x0.60` |
| 9 | Obstacles | Cars lose turns (`+0.00`) or slow down, counts match |
| 10 | Boost zones | Entering a zone applies `x1.60` multiplier |
| 10b | Boost zone overlap | Large quantum (1000 ms) still triggers zones crossed on path |
| 11 | Individual events | Breakdowns and short boosts both trigger and are counted |
| 12 | Live display | Updates in place, shows turn order, no ANSI escapes in redirected output |
| 13 | Reproducibility | Same seed gives identical output; different seed changes the race |
| 14 | Sanitizers (all features on) | Clean completed races under both TSan and ASan/UBSan |
| 15 | Stability | 40 repeated races (20 normal, 10 TSan, 10 ASan) with no errors or hangs |
| 16 | Fault check (`make faultcheck`) | Deliberately broken build triggers both turn-start and out-of-turn checks |
| 17 | Invalid input | `-l inf`, `-l nan`, `-s nan,1,1`, `-s inf,1,1`, `-n 1`, `-n 2` rejected cleanly |

## 12. Limitations

- Time quantum is simulated CPU time rather than real wall-clock sleeping.
- Maximum number of cars is `8` (`MAX_CARS` in `race.c`).
- One mutex serializes turns and weather updates, which makes seeded runs reproducible.
- Obstacles and random events are rolled per turn, so their frequency per unit of simulated time depends on the quantum.
- The weather thread is requested by the scheduler at turn boundaries instead of firing asynchronously, so weather never changes mid-turn.

## 13. Team contributions

| Name | ID | Contribution |
| --- | --- | --- |
| Yassin Ayman Mohamed | 24100464 | Core Round-Robin scheduler loop, turn handshake (`g_turn_cv`, `g_done_cv`), and cyclic ordering |
| Moaz mohamad samy salah | 24100453 | Car thread implementation, status transitions (`waiting`/`running`/`finished`/`blocked`), and finish handling |
| Mazen Ahmed Mawhoub Ahmed | 24102131 | Weather thread, weather modifiers (clear/rain/fog), and synchronization with `g_mutex` |
| Mohamed Mostafa | 24100443 | Obstacles, boost zones, pit stops, individual car events, and seeded RNG |
| Sherif hassan aly | 2412135 | CLI argument parsing, config file loader, input validation, and track display/animation |
| Moaz Mohamed Alyan | 24102361 | Testing, sanitizer runs (TSan/ASan), screenshots, documentation, and report preparation |
