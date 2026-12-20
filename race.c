/*
 * CSE233 Operating Systems - Semester Project
 * Round-Robin Racing Game
 *
 * A race track is shared by N car threads. The main thread is the
 * round-robin scheduler: it grants one time quantum to the next eligible
 * car, waits for that turn to end, and then moves on to the next car in
 * the cyclic order. A second worker thread (the weather thread) changes the
 * track conditions periodically and the cars feel the new conditions in
 * their next turn.
 *
 * All shared race data is protected by one mutex and every handover uses
 * condition variables, so no thread ever busy-waits.
 *
 * Build:  make          (or: gcc -std=c11 -O2 -Wall -Wextra -pthread race.c -o race)
 * Run  :  ./race --help
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_CARS             8
#define MIN_CARS             3   /* the brief asks for at least three */
#define DEFAULT_CARS         3
#define DEFAULT_LENGTH       100.0
#define DEFAULT_QUANTUM      100
#define DEFAULT_PIT          30.0
#define BAR_WIDTH            40
#define MAX_IDLE_ROUNDS      4
#define DEFAULT_SPEED0       24.0
#define DEFAULT_SPEED_D      4.0
#define MIN_SPEED            1.0
#define DEFAULT_SEED         2026ULL

#define DEFAULT_WEATHER_MS   1500
#define DEFAULT_OBSTACLE_PCT 8
#define DEFAULT_EVENT_PCT    6
#define DEFAULT_BOOST_EVERY  25.0
#define DEFAULT_BOOST_WIDTH  6.0
#define DEFAULT_BOOST_TURNS  3
#define DEFAULT_SLOW_TURNS   2
#define DEFAULT_FRAME_DELAY  60

#define WEATHER_FACTOR_CLEAR 1.00
#define WEATHER_FACTOR_RAIN  0.75
#define WEATHER_FACTOR_FOG   0.60
#define ZONE_BOOST_FACTOR    1.60
#define EVENT_BOOST_FACTOR   1.50
#define SLOW_FACTOR          0.50

#define EVENT_NONE   0
#define EVENT_BOOST  1
#define EVENT_SLOW   2

/* ------------------------------------------------------------------ */
/* Data types                                                          */
/* ------------------------------------------------------------------ */

typedef enum {
    CAR_WAITING = 0,   /* ready, waiting for the scheduler to pick it     */
    CAR_RUNNING,       /* holds the CPU for the current quantum           */
    CAR_FINISHED,      /* crossed the finish line, never scheduled again  */
    CAR_BLOCKED        /* in the pits or broken down, skipped             */
} car_status_t;

typedef enum {
    RACE_RUNNING = 0,
    RACE_FINISHED,
    RACE_STOPPED
} race_state_t;

typedef enum {
    WEATHER_CLEAR = 0,
    WEATHER_RAIN,
    WEATHER_FOG
} weather_t;

typedef struct {
    int          id;           /* 1-based car number shown to the user    */
    int          slot;         /* 0-based index into the shared arrays    */
    double       speed;        /* units per second of simulated CPU time  */

    double       position;
    car_status_t status;
    int          finish_order;
    int          unblock_round;
    double       next_pit;
    long         turns;
    long         cpu_ms;

    /* temporary speed modifier from a boost zone, a boost event or an
     * obstacle that damaged the car */
    double       speed_factor;      /* 1.0 when there is no modifier      */
    int          factor_turns_left;
    int          factor_kind;       /* EVENT_NONE, EVENT_BOOST, EVENT_SLOW */
    int          boost_zone_used;   /* last boost zone this car already used */

    /* counters for the final report */
    long         stalls;
    long         obstacles;
    long         boosts;
    long         breakdowns;

    pthread_t    thread;
    int          started;
} car_t;

static const char *status_name(car_status_t s)
{
    switch (s) {
    case CAR_WAITING:  return "waiting";
    case CAR_RUNNING:  return "running";
    case CAR_FINISHED: return "finished";
    case CAR_BLOCKED:  return "blocked";
    default:           return "unknown";
    }
}

static const char *weather_name(weather_t w)
{
    switch (w) {
    case WEATHER_CLEAR: return "clear";
    case WEATHER_RAIN:  return "rain";
    case WEATHER_FOG:   return "fog";
    default:            return "unknown";
    }
}

static double weather_factor(weather_t w)
{
    switch (w) {
    case WEATHER_CLEAR: return WEATHER_FACTOR_CLEAR;
    case WEATHER_RAIN:  return WEATHER_FACTOR_RAIN;
    case WEATHER_FOG:   return WEATHER_FACTOR_FOG;
    default:            return 1.0;
    }
}

/* Wet and foggy tracks make hazards more likely. */
static double weather_hazard_scale(weather_t w)
{
    switch (w) {
    case WEATHER_CLEAR: return 1.0;
    case WEATHER_RAIN:  return 1.5;
    case WEATHER_FOG:   return 1.2;
    default:            return 1.0;
    }
}

/* ------------------------------------------------------------------ */
/* Shared race data - every field below is protected by g_mutex        */
/* ------------------------------------------------------------------ */

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

/* one condition variable per car: "it is your turn now" */
static pthread_cond_t  g_turn_cv[MAX_CARS];
/* scheduler waits here while a granted turn is still running */
static pthread_cond_t  g_done_cv = PTHREAD_COND_INITIALIZER;
/* scheduler asks the weather thread for an update */
static pthread_cond_t  g_weather_request_cv = PTHREAD_COND_INITIALIZER;
/* weather thread publishes an update (releases the scheduler) */
static pthread_cond_t  g_weather_done_cv = PTHREAD_COND_INITIALIZER;

static car_t        g_cars[MAX_CARS];
static int          g_num_cars   = DEFAULT_CARS;
static double       g_track      = DEFAULT_LENGTH;
static int          g_quantum_ms = DEFAULT_QUANTUM;
static double       g_pit_every  = DEFAULT_PIT;
static int          g_max_rounds = 0;
static int          g_snap_every = 1;
static int          g_verbose    = 0;

static race_state_t g_state      = RACE_RUNNING;
static int          g_current_car = -1;
static int          g_turn_active = 0;
static int          g_round       = 1;
static int          g_rounds_started = 0;
static int          g_finish_count = 0;
static long         g_grants      = 0;
static long         g_inv_failures = 0;
static long         g_inv_checks = 0;            /* invariant checks run     */
static long         g_inv_checks_turn_start = 0; /* ... at the start of a turn */
static long         g_overturn_checks = 0;       /* out-of-turn write checks    */
static long         g_overturn_writes = 0;       /* ... and what they caught    */
/* every car's position at the instant the current turn began */
static double       g_turn_start_pos[MAX_CARS];
static double       g_shadow_pos[MAX_CARS];

/* simulated race clock, in milliseconds of CPU time handed out so far */
static long         g_race_clock_ms = 0;

/* weather, owned by the weather thread, read by the cars */
static weather_t    g_weather      = WEATHER_CLEAR;
static unsigned     g_weather_seq  = 0;
static int          g_weather_period_ms = DEFAULT_WEATHER_MS;
static long         g_next_weather_ms   = DEFAULT_WEATHER_MS;
static int          g_weather_request   = 0;
static int          g_weather_done      = 0;
static int          g_weather_changes   = 0;
static pthread_t    g_weather_thread;
static int          g_weather_started   = 0;

/* random events */
static unsigned long long g_seed      = DEFAULT_SEED;
static unsigned long long g_rng_state = DEFAULT_SEED;
static int          g_obstacle_pct = DEFAULT_OBSTACLE_PCT;
static int          g_event_pct    = DEFAULT_EVENT_PCT;
static double       g_boost_every  = DEFAULT_BOOST_EVERY;
static double       g_boost_width  = DEFAULT_BOOST_WIDTH;
static int          g_boost_turns  = DEFAULT_BOOST_TURNS;
static int          g_slow_turns   = DEFAULT_SLOW_TURNS;
static long         g_obstacle_count = 0;
static long         g_boost_count    = 0;
static long         g_breakdown_count = 0;
static long         g_stall_count    = 0;

/* display */
static int          g_animate      = 0;   /* decided from isatty at start-up */
static int          g_animate_forced = 0;
static int          g_frame_delay_ms = DEFAULT_FRAME_DELAY;
/* Keep the last few event messages so the display doesn't lose them when
 * multiple events happen in one round. Guarded by g_mutex. */
#define EVENT_RING 4
static char         g_event_ring[EVENT_RING][200] = { "race about to start" };
static int          g_event_head  = 1;   /* next slot to write              */
static int          g_event_total = 1;   /* announcements kept in the ring  */
/* The winner line is kept out of the ring: in animated mode it must never
 * scroll away while the remaining cars finish. */
static char         g_winner_line[200] = "";

static volatile sig_atomic_t g_interrupted = 0;

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */

static void die(const char *fmt, ...)
{
    va_list ap;

    fprintf(stderr, "error: ");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

static int round_to_int(double v)
{
    return (int)(v + (v < 0.0 ? -0.5 : 0.5));
}

static void on_sigint(int signo)
{
    (void)signo;
    g_interrupted = 1;
}

/* xorshift64* - small, fast, and every call happens with g_mutex held, so
 * the sequence is shared safely between the car threads and the weather
 * thread and the race stays reproducible for a given seed. */
static unsigned rng_next(void)
{
    g_rng_state ^= g_rng_state << 13;
    g_rng_state ^= g_rng_state >> 7;
    g_rng_state ^= g_rng_state << 17;
    return (unsigned)(g_rng_state >> 33);
}

/* 1 chance in `pct` percent */
static int roll_percent(int pct)
{
    if (pct <= 0)
        return 0;
    if (pct >= 100)
        return 1;
    return (int)(rng_next() % 100u) < pct;
}

/* Record an event for the display. In plain mode it is printed at once; in
 * animated mode it becomes the footer of the next frame, so it cannot tear
 * the frame. Callers must hold g_mutex. */
static void announce(const char *fmt, ...)
{
    va_list ap;

    char *slot = g_event_ring[g_event_head];

    va_start(ap, fmt);
    vsnprintf(slot, sizeof g_event_ring[0], fmt, ap);
    va_end(ap);

    g_event_head = (g_event_head + 1) % EVENT_RING;
    if (g_event_total < EVENT_RING)
        g_event_total++;

    if (!g_animate) {
        printf("  %s\n", slot);
        fflush(stdout);
    }
}

static int in_boost_zone(double pos, int *index)
{
    int k;

    if (g_boost_every <= 0.0 || g_boost_width <= 0.0)
        return 0;
    for (k = 1; (double)k * g_boost_every < g_track; k++) {
        double start = (double)k * g_boost_every;
        if (pos >= start && pos < start + g_boost_width) {
            if (index != NULL)
                *index = k;
            return 1;
        }
    }
    return 0;
}

/* Check if the segment [from, to] crosses any boost zone this car hasn't
 * used yet (`after` is the last used zone index). */
static int zone_on_path(double from, double to, int after, int *index)
{
    int k;

    if (g_boost_every <= 0.0 || g_boost_width <= 0.0)
        return 0;
    if (to < from) {                /* never expected, but stay well defined */
        double tmp = from;
        from = to;
        to = tmp;
    }
    for (k = (after < 1 ? 1 : after + 1);
         (double)k * g_boost_every < g_track; k++) {
        double start = (double)k * g_boost_every;
        if (start > to)
            break;
        if (from < start + g_boost_width) {
            if (index != NULL)
                *index = k;
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Invariant checking (called with g_mutex held)                       */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* Out-of-turn writes                                                 */
/* ------------------------------------------------------------------ */

/* Called with g_mutex held at the instant a turn starts: remember where every
 * car stands. */
static void snapshot_turn_start(void)
{
    for (int i = 0; i < g_num_cars; i++)
        g_turn_start_pos[i] = g_cars[i].position;
}

/* Check at the end of a turn that no other car changed position. */
static void check_only_active_car_moved(const car_t *c)
{
    g_overturn_checks++;

    for (int i = 0; i < g_num_cars; i++) {
        if (i == c->slot)
            continue;
        if (g_cars[i].position != g_turn_start_pos[i]) {
            g_overturn_writes++;
            g_inv_failures++;
            fprintf(stderr,
                    "INVARIANT (out-of-turn write): car %d moved from %.3f to "
                    "%.3f while car %d held the turn\n",
                    g_cars[i].id, g_turn_start_pos[i], g_cars[i].position, c->id);
        }
    }
}

static void check_invariants(const char *where)
{
    int running = 0;
    int finished = 0;

    g_inv_checks++;
    if (strcmp(where, "turn start") == 0)
        g_inv_checks_turn_start++;

    for (int i = 0; i < g_num_cars; i++) {
        const car_t *c = &g_cars[i];

        if (c->status == CAR_RUNNING) {
            running++;
            if (g_current_car != c->id) {
                g_inv_failures++;
                fprintf(stderr,
                        "INVARIANT (%s): car %d is running but current car is %d\n",
                        where, c->id, g_current_car);
            }
        }
        if (c->status == CAR_FINISHED)
            finished++;

        if (c->position < g_shadow_pos[i] - 1e-9) {
            g_inv_failures++;
            fprintf(stderr,
                    "INVARIANT (%s): car %d moved backwards (%.3f < %.3f)\n",
                    where, c->id, c->position, g_shadow_pos[i]);
        }
        g_shadow_pos[i] = c->position;

        if (c->speed_factor < 0.0 || c->speed_factor > 4.0) {
            g_inv_failures++;
            fprintf(stderr, "INVARIANT (%s): car %d has speed factor %.3f\n",
                    where, c->id, c->speed_factor);
        }
        if (c->factor_turns_left < 0) {
            g_inv_failures++;
            fprintf(stderr, "INVARIANT (%s): car %d has %d modifier turns left\n",
                    where, c->id, c->factor_turns_left);
        }
    }

    if (running > 1) {
        g_inv_failures++;
        fprintf(stderr, "INVARIANT (%s): %d cars running at the same time\n",
                where, running);
    }
    if (finished != g_finish_count) {
        g_inv_failures++;
        fprintf(stderr, "INVARIANT (%s): %d cars marked finished, counter is %d\n",
                where, finished, g_finish_count);
    }
    if (g_weather != WEATHER_CLEAR && g_weather != WEATHER_RAIN &&
        g_weather != WEATHER_FOG) {
        g_inv_failures++;
        fprintf(stderr, "INVARIANT (%s): bad weather value %d\n",
                where, (int)g_weather);
    }
    if (g_weather_seq != (unsigned)g_weather_changes) {
        g_inv_failures++;
        fprintf(stderr, "INVARIANT (%s): weather seq %u, changes %d\n",
                where, g_weather_seq, g_weather_changes);
    }
}

/* ------------------------------------------------------------------ */
/* Car thread                                                          */
/* ------------------------------------------------------------------ */

/*
 * A car only ever runs inside a turn granted by the scheduler. It sleeps
 * on its own condition variable until the scheduler sets g_current_car to
 * its id and signals it; when the turn is over it hands control back by
 * signalling g_done_cv. Everything it touches is under g_mutex.
 */
static void *car_thread(void *arg)
{
    car_t *c = (car_t *)arg;

    pthread_mutex_lock(&g_mutex);

    for (;;) {
        while (g_state == RACE_RUNNING &&
               !(g_turn_active && g_current_car == c->id)) {
            if (pthread_cond_wait(&g_turn_cv[c->slot], &g_mutex) != 0) {
                fprintf(stderr, "car %d: pthread_cond_wait failed\n", c->id);
                g_state = RACE_STOPPED;
                pthread_cond_broadcast(&g_done_cv);
                pthread_mutex_unlock(&g_mutex);
                return NULL;
            }
        }

        if (g_state != RACE_RUNNING)
            break;                      /* race stopped: leave the track */

        /* Check invariants right after the car wakes up so we verify only this
         * car is marked RUNNING while holding the mutex. */
        check_invariants("turn start");
        snapshot_turn_start();

        /* ---- our turn: only this car may touch its own position ---- */
        {
            int stall = 0;
            int breakdown = 0;
            double wf = weather_factor(g_weather);
            double cf = (c->factor_turns_left > 0) ? c->speed_factor : 1.0;
            double delta;
            int hazard_pct;

            /* 1. a hazard on the track: debris, a wet patch, low visibility */
            hazard_pct = (int)((double)g_obstacle_pct *
                               weather_hazard_scale(g_weather));
            if (roll_percent(hazard_pct)) {
                c->obstacles++;
                if (rng_next() & 1u) {
                    stall = 1;
                    c->stalls++;
                    g_stall_count++;
                    announce("car %d hits debris and loses this turn", c->id);
                } else {
                    c->speed_factor = SLOW_FACTOR;
                    c->factor_turns_left = g_slow_turns;
                    c->factor_kind = EVENT_SLOW;
                    cf = SLOW_FACTOR;
                    g_obstacle_count++;
                    announce("car %d is damaged by debris: speed x%.2f for %d turns",
                             c->id, SLOW_FACTOR, g_slow_turns);
                }
            }

            /* 2. an individual event: a breakdown or a short boost */
            if (!stall && roll_percent(g_event_pct)) {
                if (rng_next() & 1u) {
                    breakdown = 1;
                    c->breakdowns++;
                    g_breakdown_count++;
                    announce("car %d breaks down: out for this turn and the next round",
                             c->id);
                } else {
                    c->speed_factor = EVENT_BOOST_FACTOR;
                    c->factor_turns_left = g_boost_turns;
                    c->factor_kind = EVENT_BOOST;
                    cf = EVENT_BOOST_FACTOR;
                    c->boosts++;
                    g_boost_count++;
                    announce("car %d gets a short boost: speed x%.2f for %d turns",
                             c->id, EVENT_BOOST_FACTOR, g_boost_turns);
                }
            }

            /* 3. check if the path this turn crosses a boost zone */
            if (!stall && !breakdown) {
                double probe = c->speed * (double)g_quantum_ms / 1000.0 * wf * cf;
                int zone = -1;
                if (zone_on_path(c->position, c->position + probe,
                                 c->boost_zone_used, &zone)) {
                    c->boost_zone_used = zone;
                    c->speed_factor = ZONE_BOOST_FACTOR;
                    c->factor_turns_left = g_boost_turns;
                    c->factor_kind = EVENT_BOOST;
                    cf = ZONE_BOOST_FACTOR;
                    c->boosts++;
                    g_boost_count++;
                    announce("car %d enters boost zone %d: speed x%.2f for %d turns",
                             c->id, zone, ZONE_BOOST_FACTOR, g_boost_turns);
                }
            }

            /* 4. move. A stalled or broken-down car covers no ground. */
            delta = 0.0;
            if (!stall && !breakdown)
                delta = c->speed * (double)g_quantum_ms / 1000.0 * wf * cf;

            c->position += delta;
            c->turns++;
            c->cpu_ms += g_quantum_ms;
            g_grants++;

#ifdef RACE_FAULT_INJECT
            /* Deliberately broken: this car writes another car's position.
             * The out-of-turn check at the end of the turn must catch it. */
            if (g_grants == 1) {
                for (int j = 0; j < g_num_cars; j++) {
                    if (j != c->slot) {
                        g_cars[j].position += 1.0;
                        break;
                    }
                }
            }
#endif

            if (g_verbose) {
                printf("    [round %d] car %d runs %d ms  +%.2f -> %.2f"
                       "  (weather x%.2f, car x%.2f)\n",
                       g_round, c->id, g_quantum_ms, delta, c->position,
                       wf, cf);
                fflush(stdout);
            }

            /* 5. where does this leave the car? */
            if (c->position >= g_track) {
                c->status = CAR_FINISHED;
                c->finish_order = ++g_finish_count;
                announce("car %d crossed the finish line at %.2f units - finishing position %d",
                         c->id, c->position, c->finish_order);
                if (c->finish_order == 1) {
                    snprintf(g_winner_line, sizeof g_winner_line,
                             "WINNER: car %d is the first to finish", c->id);
                    announce("%s", g_winner_line);
                }
            } else if (breakdown) {
                c->status = CAR_BLOCKED;
                c->unblock_round = g_round + 2;   /* sits out the next round */
            } else if (g_pit_every > 0.0 && c->position >= c->next_pit) {
                c->status = CAR_BLOCKED;
                c->unblock_round = g_round + 2;
                while (c->next_pit <= c->position)
                    c->next_pit += g_pit_every;
                announce("car %d enters the pits at %.2f units, blocked for round %d",
                         c->id, c->position, g_round + 1);
            } else {
                c->status = CAR_WAITING;
            }

            /* 6. age the temporary speed modifier */
            if (c->factor_turns_left > 0) {
                c->factor_turns_left--;
                if (c->factor_turns_left == 0) {
                    c->speed_factor = 1.0;
                    c->factor_kind = EVENT_NONE;
                }
            }
        }

        check_invariants("end of turn");
        check_only_active_car_moved(c);

        g_turn_active = 0;
        pthread_cond_signal(&g_done_cv);

        if (c->status == CAR_FINISHED)
            break;
    }

    pthread_mutex_unlock(&g_mutex);
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Weather thread                                                      */
/* ------------------------------------------------------------------ */

/*
 * The scheduler signals g_weather_request_cv when the simulated clock
 * reaches the next weather boundary. This thread picks the new conditions,
 * publishes them in the shared state and broadcasts g_weather_done_cv,
 * which releases the scheduler. Cars read the published weather at the
 * start of every turn, so the change reaches them through the same mutex.
 */
static void *weather_thread(void *arg)
{
    (void)arg;

    pthread_mutex_lock(&g_mutex);

    for (;;) {
        while (g_state == RACE_RUNNING && !g_weather_request) {
            if (pthread_cond_wait(&g_weather_request_cv, &g_mutex) != 0) {
                fprintf(stderr, "weather thread: pthread_cond_wait failed\n");
                g_state = RACE_STOPPED;
                pthread_cond_broadcast(&g_weather_done_cv);
                pthread_mutex_unlock(&g_mutex);
                return NULL;
            }
        }
        if (g_state != RACE_RUNNING)
            break;

        {
            weather_t old = g_weather;
            weather_t next;
            unsigned r = rng_next() % 100u;

            if (r < 40u)
                next = WEATHER_CLEAR;
            else if (r < 75u)
                next = WEATHER_RAIN;
            else
                next = WEATHER_FOG;

            /* the point of the update is a change, so never repeat */
            if (next == old)
                next = (weather_t)(((int)next + 1) % 3);

            g_weather = next;
            g_weather_seq++;
            g_weather_changes++;
            g_next_weather_ms = g_race_clock_ms + g_weather_period_ms;

            announce("weather changes to %s: car speed x%.2f (hazards x%.1f)",
                     weather_name(next), weather_factor(next),
                     weather_hazard_scale(next));
            check_invariants("weather update");
        }

        g_weather_request = 0;
        g_weather_done = 1;
        pthread_cond_broadcast(&g_weather_done_cv);
    }

    pthread_mutex_unlock(&g_mutex);
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Terminal colours, used only when the live display is on             */
/* ------------------------------------------------------------------ */

#define C_RESET "\033[0m"
#define C_BOLD  "\033[1m"
#define C_DIM   "\033[2m"
#define C_GREEN "\033[32m"
#define C_YELL  "\033[33m"
#define C_CYAN  "\033[36m"

/* ------------------------------------------------------------------ */
/* Track display (called with g_mutex held)                            */
/* ------------------------------------------------------------------ */

static const char *col(const char *code)
{
    return g_animate ? code : "";
}

static void draw_track(int next_car)
{
    char bar[BAR_WIDTH + 1];
    double wf = weather_factor(g_weather);
    int weather_left = -1;

    if (g_weather_period_ms > 0) {
        weather_left = (int)(g_next_weather_ms - g_race_clock_ms);
        if (weather_left < 0)
            weather_left = 0;
    }

    if (g_animate)
        printf("\033[H\033[2J");
    else
        printf("\n");

    printf("%s round %-3d clock %-6ld %d/%d finished   next turn: ",
           col(C_BOLD), g_round, g_race_clock_ms, g_finish_count, g_num_cars);
    if (next_car >= 0)
        printf("car %d%s\n", next_car, col(C_RESET));
    else
        printf("none%s\n", col(C_RESET));

    printf("   order:");
    for (int i = 0; i < g_num_cars; i++)
        printf(" %d ->", g_cars[i].id);
    printf(" %d ...", g_cars[0].id);

    printf("   weather: %s (speed x%.2f", weather_name(g_weather), wf);
    if (weather_left >= 0)
        printf(", changes in %d ms", weather_left);
    else
        printf(", fixed");
    printf(")\n");

    for (int i = 0; i < g_num_cars; i++) {
        const car_t *c = &g_cars[i];
        double ratio = c->position / g_track;
        int filled;
        const char *tint = "";

        if (ratio < 0.0) ratio = 0.0;
        if (ratio > 1.0) ratio = 1.0;
        filled = round_to_int(ratio * BAR_WIDTH);
        if (filled < 0) filled = 0;
        if (filled > BAR_WIDTH) filled = BAR_WIDTH;

        /* the part of the track ahead of the car shows zones and pits */
        for (int k = 0; k < BAR_WIDTH; k++) {
            double pos = ((double)k + 0.5) / BAR_WIDTH * g_track;
            bar[k] = '.';
            if (in_boost_zone(pos, NULL))
                bar[k] = '~';
        }
        if (g_pit_every > 0.0) {
            for (double p = g_pit_every; p < g_track; p += g_pit_every) {
                int k = round_to_int(p / g_track * BAR_WIDTH);
                if (k >= 0 && k < BAR_WIDTH)
                    bar[k] = '|';
            }
        }
        for (int k = 0; k < filled; k++)
            bar[k] = '#';
        bar[BAR_WIDTH] = '\0';

        switch (c->status) {
        case CAR_RUNNING:  tint = C_GREEN; break;
        case CAR_FINISHED: tint = C_CYAN;  break;
        case CAR_BLOCKED:  tint = C_YELL;  break;
        default:           tint = "";      break;
        }

        printf("%s   car %d [%s] %7.2f/%-6.2f %-8s turns=%-4ld cpu=%ldms",
               col(tint), c->id, bar, c->position, g_track,
               status_name(c->status), c->turns, c->cpu_ms);

        if (c->factor_turns_left > 0 && c->factor_kind == EVENT_BOOST)
            printf("  boost x%.2f (%d)", c->speed_factor, c->factor_turns_left);
        else if (c->factor_turns_left > 0 && c->factor_kind == EVENT_SLOW)
            printf("  slow x%.2f (%d)", c->speed_factor, c->factor_turns_left);

        if (c->id == next_car)
            printf("  <== next");
        printf("%s\n", col(C_RESET));
    }

    for (int i = 0; i < g_event_total; i++) {
        int idx = (g_event_head - g_event_total + i + 2 * EVENT_RING) % EVENT_RING;
        printf("%s   %s %s%s\n", col(C_DIM),
               (i == g_event_total - 1) ? "last:" : "prev:",
               g_event_ring[idx], col(C_RESET));
    }
    if (g_animate && g_winner_line[0] != '\0')
        printf("%s   %s%s\n", col(C_BOLD), g_winner_line, col(C_RESET));
    if (g_animate)
        printf("%s   legend: # covered   ~ boost zone   | pit marker   "
               "waiting/running/finished/blocked%s\n",
               col(C_DIM), col(C_RESET));
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Configuration display                                               */
/* ------------------------------------------------------------------ */

static void print_configuration(void)
{
    printf("============================================================\n");
    printf(" CSE233 Operating Systems - Round-Robin Racing Game\n");
    printf("============================================================\n");
    printf(" Race configuration\n");
    printf("   Cars               : %d\n", g_num_cars);
    printf("   Track length       : %.2f units\n", g_track);
    printf("   Time quantum       : %d ms\n", g_quantum_ms);
    printf("   Pit-stop markers   : %s", g_pit_every > 0.0 ? "enabled" : "disabled");
    if (g_pit_every > 0.0)
        printf(", every %.2f units (1 round blocked)", g_pit_every);
    printf("\n");
    printf("   Boost zones        : ");
    if (g_boost_every > 0.0 && g_boost_width > 0.0)
        printf("every %.1f units, %.1f units wide, x%.2f for %d turns\n",
               g_boost_every, g_boost_width, ZONE_BOOST_FACTOR, g_boost_turns);
    else
        printf("disabled\n");
    printf("   Track obstacles    : ");
    if (g_obstacle_pct > 0)
        printf("%d%% per turn (lose the turn, or speed x%.2f for %d turns)\n",
               g_obstacle_pct, SLOW_FACTOR, g_slow_turns);
    else
        printf("disabled\n");
    printf("   Individual events  : ");
    if (g_event_pct > 0)
        printf("%d%% per turn (breakdown, or speed x%.2f for %d turns)\n",
               g_event_pct, EVENT_BOOST_FACTOR, g_boost_turns);
    else
        printf("disabled\n");
    printf("   Weather            : ");
    if (g_weather_period_ms > 0)
        printf("changes every %d ms of simulated time\n", g_weather_period_ms);
    else
        printf("fixed at clear\n");
    printf("                        clear x%.2f, rain x%.2f, fog x%.2f\n",
           WEATHER_FACTOR_CLEAR, WEATHER_FACTOR_RAIN, WEATHER_FACTOR_FOG);
    printf("   Random seed        : %llu\n", (unsigned long long)g_seed);
    printf("   Round limit        : %s\n",
           g_max_rounds > 0 ? "stops early" : "none (run to completion)");
    printf("   Scheduler          : round-robin, one quantum per turn\n");
    printf("   Track snapshot     : every %d round(s)\n", g_snap_every);
    printf("   Display            : %s\n",
           g_animate ? "live terminal animation" : "plain text, one block per round");

    printf("\n How the time quantum is measured\n");
    printf("   The quantum is simulated CPU time in milliseconds. One turn\n");
    printf("   gives a car exactly %d ms of CPU time. A car whose base speed\n",
           g_quantum_ms);
    printf("   is s units/second advances s * %d / 1000 units in one turn,\n",
           g_quantum_ms);
    printf("   multiplied by the weather factor and by any boost or damage\n");
    printf("   the car is carrying at that moment.\n");

    printf("\n   car   base speed        units per turn    turns to finish\n");
    for (int i = 0; i < g_num_cars; i++) {
        double per_turn = g_cars[i].speed * (double)g_quantum_ms / 1000.0;
        int needed = (per_turn > 0.0) ? (int)((g_track / per_turn) + 0.999) : -1;
        printf("   %-5d %-17.2f %-17.3f %d\n",
               g_cars[i].id, g_cars[i].speed, per_turn, needed);
    }
    printf("\n Initial race state\n");
    for (int i = 0; i < g_num_cars; i++) {
        printf("   car %d  position %.2f  status %s  speed x%.2f\n",
               g_cars[i].id, g_cars[i].position,
               status_name(g_cars[i].status), g_cars[i].speed_factor);
    }
    printf("============================================================\n");
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Scheduler                                                           */
/* ------------------------------------------------------------------ */

static int peek_next(int start)
{
    for (int k = 0; k < g_num_cars; k++) {
        int idx = (start + k) % g_num_cars;
        if (g_cars[idx].status == CAR_WAITING)
            return g_cars[idx].id;
    }
    return -1;
}

static void run_race(void)
{
    int idle_rounds = 0;

    pthread_mutex_lock(&g_mutex);

    for (;;) {
        int granted = 0;

        if (g_interrupted) {
            printf("\n  !!! SIGINT received - stopping the race !!!\n");
            g_state = RACE_STOPPED;
            break;
        }
        if (g_max_rounds > 0 && g_round > g_max_rounds) {
            printf("\n  round limit of %d reached - stopping the race\n",
                   g_max_rounds);
            g_state = RACE_STOPPED;
            break;
        }
        if (g_finish_count == g_num_cars) {
            g_state = RACE_FINISHED;
            break;
        }

        /* ---- start of one scheduling round ---- */
        for (int i = 0; i < g_num_cars; i++) {
            if (g_cars[i].status == CAR_BLOCKED &&
                g_round >= g_cars[i].unblock_round) {
                g_cars[i].status = CAR_WAITING;
                if (g_verbose)
                    printf("    [round %d] car %d is ready again\n",
                           g_round, g_cars[i].id);
            }
        }
        g_rounds_started++;

        if ((g_round - 1) % g_snap_every == 0) {
            draw_track(peek_next(0));

            /* Slow the animation down for a human, without holding the
             * mutex: no turn is in progress, so nothing can change. */
            if (g_animate && g_frame_delay_ms > 0) {
                struct timespec ts;
                ts.tv_sec = g_frame_delay_ms / 1000;
                ts.tv_nsec = (long)(g_frame_delay_ms % 1000) * 1000000L;
                pthread_mutex_unlock(&g_mutex);
                nanosleep(&ts, NULL);
                pthread_mutex_lock(&g_mutex);
            }
        }

        /* Give each eligible car one turn in cyclic order. */
        for (int k = 0; k < g_num_cars; k++) {
            int idx = k;

            if (g_cars[idx].status != CAR_WAITING)
                continue;               /* finished or blocked: skip it */

            g_current_car = g_cars[idx].id;
            g_turn_active = 1;
            g_cars[idx].status = CAR_RUNNING;
            granted++;

#ifdef RACE_FAULT_INJECT
            /* Test-only fault injection: mark a second car RUNNING on the
             * third grant so the test suite can verify the check catches it. */
            if (g_grants == 2) {
                for (int j = 0; j < g_num_cars; j++) {
                    if (j != idx && g_cars[j].status == CAR_WAITING) {
                        g_cars[j].status = CAR_RUNNING;
                        break;
                    }
                }
            }
#endif

            if (g_verbose)
                printf("  [round %d] scheduler grants a turn to car %d\n",
                       g_round, g_cars[idx].id);

            pthread_cond_signal(&g_turn_cv[g_cars[idx].slot]);

            while (g_turn_active && g_state == RACE_RUNNING)
                pthread_cond_wait(&g_done_cv, &g_mutex);

            g_current_car = -1;
            g_turn_active = 0;
            g_race_clock_ms += g_quantum_ms;

            check_invariants("after turn");

            /* ---- the weather thread's periodic update ---- */
            if (g_weather_period_ms > 0 && g_weather_started &&
                g_race_clock_ms >= g_next_weather_ms) {
                g_weather_request = 1;
                g_weather_done = 0;
                pthread_cond_signal(&g_weather_request_cv);
                while (!g_weather_done && g_state == RACE_RUNNING)
                    pthread_cond_wait(&g_weather_done_cv, &g_mutex);
                g_weather_request = 0;
            }

            if (g_state != RACE_RUNNING)
                break;
            if (g_finish_count == g_num_cars)
                break;
            if (g_interrupted || (g_max_rounds > 0 && g_round > g_max_rounds))
                break;
        }

        if (g_state != RACE_RUNNING)
            break;
        if (g_finish_count == g_num_cars) {
            g_state = RACE_FINISHED;
            break;
        }

        if (granted == 0) {
            int blocked = 0;
            for (int i = 0; i < g_num_cars; i++)
                if (g_cars[i].status == CAR_BLOCKED)
                    blocked++;
            if (blocked == 0) {
                fprintf(stderr,
                        "scheduler: no eligible car and none blocked - stopping\n");
                g_state = RACE_STOPPED;
                break;
            }
            if (++idle_rounds > MAX_IDLE_ROUNDS) {
                fprintf(stderr,
                        "scheduler: track idle for %d rounds - stopping\n",
                        idle_rounds);
                g_state = RACE_STOPPED;
                break;
            }
        } else {
            idle_rounds = 0;
        }

        g_round++;
    }

    /* Wake every worker so the waiting threads can leave. */
    if (g_state == RACE_RUNNING)
        g_state = RACE_STOPPED;
    for (int i = 0; i < g_num_cars; i++)
        pthread_cond_broadcast(&g_turn_cv[i]);
    pthread_cond_broadcast(&g_done_cv);
    pthread_cond_broadcast(&g_weather_request_cv);
    pthread_cond_broadcast(&g_weather_done_cv);

    pthread_mutex_unlock(&g_mutex);
}

/* ------------------------------------------------------------------ */
/* Final report                                                        */
/* ------------------------------------------------------------------ */

static void print_final_report(int cars_joined, int weather_joined)
{
    printf("\n============================================================\n");
    if (g_state == RACE_FINISHED)
        printf(" Race finished - every car reached the finish line\n");
    else
        printf(" Race stopped - not every car reached the finish line\n");
    printf("============================================================\n");

    if (g_finish_count > 0) {
        for (int i = 0; i < g_num_cars; i++)
            if (g_cars[i].finish_order == 1)
                printf(" Winner: car %d (first to reach %.2f units, %.2f covered)\n",
                       g_cars[i].id, g_track, g_cars[i].position);

        printf("\n Finishing order\n");
        for (int place = 1; place <= g_finish_count; place++)
            for (int i = 0; i < g_num_cars; i++)
                if (g_cars[i].finish_order == place)
                    printf("   %d. car %d  final position %7.2f  turns %-4ld cpu %ld ms\n",
                           place, g_cars[i].id, g_cars[i].position,
                           g_cars[i].turns, g_cars[i].cpu_ms);
    } else {
        printf(" No car finished the race.\n");
    }

    printf("\n All cars at the end\n");
    for (int i = 0; i < g_num_cars; i++)
        printf("   car %d  position %7.2f  status %-8s turns %-4ld cpu %ld ms"
               "  boosts %ld  obstacles %ld  breakdowns %ld  stalls %ld\n",
               g_cars[i].id, g_cars[i].position, status_name(g_cars[i].status),
               g_cars[i].turns, g_cars[i].cpu_ms, g_cars[i].boosts,
               g_cars[i].obstacles, g_cars[i].breakdowns, g_cars[i].stalls);

    printf("\n Race summary\n");
    printf("   rounds run       : %d\n", g_rounds_started);
    printf("   turns granted    : %ld\n", g_grants);
    printf("   simulated CPU    : %ld ms total\n", g_race_clock_ms);
    printf("   weather changes  : %d (final conditions: %s)\n",
           g_weather_changes, weather_name(g_weather));
    printf("   boost zones/events used : %ld\n", g_boost_count);
    printf("   obstacle hits    : %ld (%ld of them cost a turn)\n",
           g_obstacle_count + g_stall_count, g_stall_count);
    printf("   breakdowns       : %ld\n", g_breakdown_count);
    printf("   invariant checks : %s (%ld failures)\n",
           g_inv_failures == 0 ? "passed" : "FAILED", g_inv_failures);
    printf("   invariants run   : %ld checks, %ld of them at the start of a turn\n",
           g_inv_checks, g_inv_checks_turn_start);
    printf("   out-of-turn writes: %ld (checked at %ld turn ends)\n",
           g_overturn_writes, g_overturn_checks);
    printf("   threads joined   : %d cars + %d weather\n",
           cars_joined, weather_joined);
    printf("============================================================\n");
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/* Argument parsing                                                    */
/* ------------------------------------------------------------------ */

static void usage(FILE *out, const char *prog)
{
    fprintf(out,
        "Round-Robin Racing Game - CSE233 Operating Systems project\n"
        "\n"
        "Usage: %s [options]\n"
        "\n"
        "Race\n"
        "  -n, --cars N          number of car threads, %d..%d (default %d)\n"
        "  -l, --length L        finish-line distance in units (default %.0f)\n"
        "  -q, --quantum MS      time quantum in ms of simulated CPU time\n"
        "                        (default %d)\n"
        "  -s, --speeds LIST     comma-separated base speeds, units/second\n"
        "                        (default %.0f,%.0f,%.0f for three cars)\n"
        "  -p, --pit-every U     pit-stop marker every U units, 0 disables\n"
        "                        (default %.0f)\n"
        "  -m, --max-rounds R    stop after R rounds, 0 = no limit (default 0)\n"
        "\n"
        "Track events\n"
        "  -o, --obstacles PCT   chance per turn of hitting an obstacle, in\n"
        "                        percent, 0 disables (default %d)\n"
        "  -e, --events PCT      chance per turn of a breakdown or a short\n"
        "                        boost, in percent, 0 disables (default %d)\n"
        "  -b, --boost-every U   boost zone every U units, 0 disables\n"
        "                        (default %.0f)\n"
        "  -B, --boost-width W   width of a boost zone in units (default %.0f)\n"
        "  -t, --boost-turns N   turns a boost lasts (default %d)\n"
        "      --slow-turns N    turns an obstacle slowdown lasts (default %d)\n"
        "  -S, --seed S          random seed, for reproducible races\n"
        "                        (default %llu)\n"
        "\n"
        "Weather\n"
        "  -w, --weather-every MS  simulated ms between weather changes,\n"
        "                          0 keeps the weather clear (default %d)\n"
        "\n"
        "Display\n"
        "  -d, --snapshot N      redraw the track every N rounds (default 1)\n"
        "  -a, --animate         force the live terminal animation\n"
        "  -A, --no-animate      force plain text output\n"
        "      --frame-delay MS  pause between animation frames (default %d)\n"
        "  -v, --verbose         log every turn as it happens\n"
        "  -f, --config FILE     read options from FILE (see README)\n"
        "  -h, --help            show this help\n"
        "\n"
        "The live animation switches itself on when stdout is a terminal.\n"
        "Press Ctrl-C during a race to stop it cleanly.\n",
        prog, MIN_CARS, MAX_CARS, DEFAULT_CARS, DEFAULT_LENGTH, DEFAULT_QUANTUM,
        DEFAULT_SPEED0, DEFAULT_SPEED0 - DEFAULT_SPEED_D,
        DEFAULT_SPEED0 - 2 * DEFAULT_SPEED_D, DEFAULT_PIT,
        DEFAULT_OBSTACLE_PCT, DEFAULT_EVENT_PCT, DEFAULT_BOOST_EVERY,
        DEFAULT_BOOST_WIDTH, DEFAULT_BOOST_TURNS, DEFAULT_SLOW_TURNS,
        (unsigned long long)DEFAULT_SEED, DEFAULT_WEATHER_MS,
        DEFAULT_FRAME_DELAY);
}

static void set_cars(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < MIN_CARS || n > MAX_CARS)
        die("number of cars must be an integer from %d to %d (got '%s')",
            MIN_CARS, MAX_CARS, v);
    g_num_cars = (int)n;
}

static void set_length(const char *v)
{
    char *end = NULL;
    double d = strtod(v, &end);
    if (end == v || *end != '\0' || !isfinite(d) || d <= 0.0)
        die("track length must be a finite positive number (got '%s')", v);
    g_track = d;
}

static void set_quantum(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 1 || n > 100000)
        die("time quantum must be a positive integer in ms (got '%s')", v);
    g_quantum_ms = (int)n;
}

static void set_pit(const char *v)
{
    char *end = NULL;
    double d = strtod(v, &end);
    if (end == v || *end != '\0' || !isfinite(d) || d < 0.0)
        die("pit-stop interval must be zero or a finite positive number (got '%s')", v);
    g_pit_every = d;
}

static void set_max_rounds(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 0)
        die("round limit must be zero or a positive integer (got '%s')", v);
    g_max_rounds = (int)n;
}

static void set_snapshot(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 1)
        die("snapshot interval must be a positive integer (got '%s')", v);
    g_snap_every = (int)n;
}

static void set_percent(const char *v, int *slot, const char *what)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 0 || n > 100)
        die("%s chance must be a percentage from 0 to 100 (got '%s')", what, v);
    *slot = (int)n;
}

static void set_weather_period(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 0 || n > 1000000)
        die("weather period must be zero or a positive number of ms (got '%s')", v);
    g_weather_period_ms = (int)n;
}

static void set_boost_every(const char *v)
{
    char *end = NULL;
    double d = strtod(v, &end);
    if (end == v || *end != '\0' || !isfinite(d) || d < 0.0)
        die("boost-zone spacing must be zero or a finite positive number (got '%s')", v);
    g_boost_every = d;
}

static void set_boost_width(const char *v)
{
    char *end = NULL;
    double d = strtod(v, &end);
    if (end == v || *end != '\0' || !isfinite(d) || d < 0.0)
        die("boost-zone width must be zero or a finite positive number (got '%s')", v);
    g_boost_width = d;
}

static void set_turns(const char *v, int *slot, const char *what)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 0 || n > 1000)
        die("%s must be zero or a positive number of turns (got '%s')", what, v);
    *slot = (int)n;
}

static void set_seed(const char *v)
{
    char *end = NULL;
    unsigned long long s = strtoull(v, &end, 10);
    if (end == v || *end != '\0')
        die("seed must be a non-negative integer (got '%s')", v);
    g_seed = s;
}

static void set_frame_delay(const char *v)
{
    char *end = NULL;
    long n = strtol(v, &end, 10);
    if (end == v || *end != '\0' || n < 0 || n > 5000)
        die("frame delay must be between 0 and 5000 ms (got '%s')", v);
    g_frame_delay_ms = (int)n;
}

static double g_speed_list[MAX_CARS];
static int    g_speed_count = 0;

static void set_speeds(const char *v)
{
    const char *p = v;

    g_speed_count = 0;
    if (*p == '\0')
        die("speed list is empty");
    while (*p != '\0') {
        char *end = NULL;
        double d = strtod(p, &end);
        if (end == p || !isfinite(d) || d < MIN_SPEED)
            die("speeds must be finite positive numbers in units/second (got '%s')", v);
        if (g_speed_count >= MAX_CARS)
            die("too many speeds given (maximum is %d)", MAX_CARS);
        g_speed_list[g_speed_count++] = d;
        p = end;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == ',') {
            p++;
            while (*p == ' ' || *p == '\t')
                p++;
        } else if (*p != '\0') {
            die("speeds must be separated by commas (got '%s')", v);
        }
    }
}

static void read_config_file(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[512];
    int lineno = 0;

    if (f == NULL)
        die("cannot open config file '%s'", path);

    while (fgets(line, sizeof line, f) != NULL) {
        char *key;
        char *val;
        char *hash;

        lineno++;

        hash = strchr(line, '#');
        if (hash != NULL)
            *hash = '\0';

        key = line;
        while (*key == ' ' || *key == '\t')
            key++;
        if (*key == '\n' || *key == '\r' || *key == '\0')
            continue;

        val = key;
        while (*val != '\0' && *val != ' ' && *val != '\t')
            val++;
        if (*val != '\0') {
            *val = '\0';
            val++;
            while (*val == ' ' || *val == '\t')
                val++;
        }
        {
            size_t len = strlen(val);
            while (len > 0 && (val[len - 1] == '\n' || val[len - 1] == '\r' ||
                               val[len - 1] == ' ' || val[len - 1] == '\t'))
                val[--len] = '\0';
        }
        if (*val == '\0') {
            fprintf(stderr, "%s:%d: missing value for '%s'\n", path, lineno, key);
            fclose(f);
            exit(EXIT_FAILURE);
        }

        if (strcmp(key, "cars") == 0)                set_cars(val);
        else if (strcmp(key, "length") == 0)         set_length(val);
        else if (strcmp(key, "quantum") == 0)        set_quantum(val);
        else if (strcmp(key, "speeds") == 0)         set_speeds(val);
        else if (strcmp(key, "pit_every") == 0)      set_pit(val);
        else if (strcmp(key, "max_rounds") == 0)     set_max_rounds(val);
        else if (strcmp(key, "snapshot_every") == 0) set_snapshot(val);
        else if (strcmp(key, "verbose") == 0)        g_verbose = atoi(val) != 0;
        else if (strcmp(key, "obstacles") == 0)      set_percent(val, &g_obstacle_pct, "obstacle");
        else if (strcmp(key, "events") == 0)         set_percent(val, &g_event_pct, "event");
        else if (strcmp(key, "boost_every") == 0)    set_boost_every(val);
        else if (strcmp(key, "boost_width") == 0)    set_boost_width(val);
        else if (strcmp(key, "boost_turns") == 0)    set_turns(val, &g_boost_turns, "boost turns");
        else if (strcmp(key, "slow_turns") == 0)     set_turns(val, &g_slow_turns, "slowdown turns");
        else if (strcmp(key, "weather_every") == 0)  set_weather_period(val);
        else if (strcmp(key, "seed") == 0)           set_seed(val);
        else if (strcmp(key, "frame_delay") == 0)    set_frame_delay(val);
        else if (strcmp(key, "animate") == 0)        { g_animate = atoi(val) != 0; g_animate_forced = 1; }
        else {
            fprintf(stderr, "%s:%d: unknown option '%s'\n", path, lineno, key);
            fclose(f);
            exit(EXIT_FAILURE);
        }
    }
    fclose(f);
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    int cars_joined = 0;
    int weather_joined = 0;
    int rc = EXIT_SUCCESS;

    /* Pass 1: configuration files first, so command-line flags win. */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--config") == 0) {
            if (i + 1 >= argc)
                die("option '%s' needs a file name", argv[i]);
            read_config_file(argv[i + 1]);
        }
    }

    /* Pass 2: command-line options. */
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;

        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            usage(stdout, argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(a, "-n") == 0 || strcmp(a, "--cars") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_cars(v); i++;
        } else if (strcmp(a, "-l") == 0 || strcmp(a, "--length") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_length(v); i++;
        } else if (strcmp(a, "-q") == 0 || strcmp(a, "--quantum") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_quantum(v); i++;
        } else if (strcmp(a, "-s") == 0 || strcmp(a, "--speeds") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_speeds(v); i++;
        } else if (strcmp(a, "-p") == 0 || strcmp(a, "--pit-every") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_pit(v); i++;
        } else if (strcmp(a, "-m") == 0 || strcmp(a, "--max-rounds") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_max_rounds(v); i++;
        } else if (strcmp(a, "-d") == 0 || strcmp(a, "--snapshot") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_snapshot(v); i++;
        } else if (strcmp(a, "-o") == 0 || strcmp(a, "--obstacles") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_percent(v, &g_obstacle_pct, "obstacle"); i++;
        } else if (strcmp(a, "-e") == 0 || strcmp(a, "--events") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_percent(v, &g_event_pct, "event"); i++;
        } else if (strcmp(a, "-b") == 0 || strcmp(a, "--boost-every") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_boost_every(v); i++;
        } else if (strcmp(a, "-B") == 0 || strcmp(a, "--boost-width") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_boost_width(v); i++;
        } else if (strcmp(a, "-t") == 0 || strcmp(a, "--boost-turns") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_turns(v, &g_boost_turns, "boost turns"); i++;
        } else if (strcmp(a, "--slow-turns") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_turns(v, &g_slow_turns, "slowdown turns"); i++;
        } else if (strcmp(a, "-S") == 0 || strcmp(a, "--seed") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_seed(v); i++;
        } else if (strcmp(a, "-w") == 0 || strcmp(a, "--weather-every") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_weather_period(v); i++;
        } else if (strcmp(a, "--frame-delay") == 0) {
            if (v == NULL) die("option '%s' needs a value", a);
            set_frame_delay(v); i++;
        } else if (strcmp(a, "-a") == 0 || strcmp(a, "--animate") == 0) {
            g_animate = 1; g_animate_forced = 1;
        } else if (strcmp(a, "-A") == 0 || strcmp(a, "--no-animate") == 0) {
            g_animate = 0; g_animate_forced = 1;
        } else if (strcmp(a, "-f") == 0 || strcmp(a, "--config") == 0) {
            if (v == NULL) die("option '%s' needs a file name", a);
            i++;                        /* already read in pass 1 */
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--verbose") == 0) {
            g_verbose = 1;
        } else {
            fprintf(stderr, "error: unknown option '%s'\n\n", a);
            usage(stderr, argv[0]);
            return EXIT_FAILURE;
        }
    }

    /* The live animation only makes sense on a terminal. */
    if (!g_animate_forced)
        g_animate = isatty(STDOUT_FILENO) ? 1 : 0;

    g_next_weather_ms = g_weather_period_ms;

    /* xorshift needs a non-zero state */
    g_rng_state = (g_seed != 0ULL) ? g_seed : 1ULL;

    /* ---- build the cars ---- */
    if (g_speed_count == 0) {
        for (int i = 0; i < g_num_cars; i++) {
            double s = DEFAULT_SPEED0 - DEFAULT_SPEED_D * (double)i;
            g_speed_list[i] = (s < MIN_SPEED) ? MIN_SPEED : s;
        }
        g_speed_count = g_num_cars;
    }
    for (int i = 0; i < g_num_cars; i++) {
        car_t *c = &g_cars[i];
        int pick = (i < g_speed_count) ? i : (g_speed_count - 1);

        memset(c, 0, sizeof *c);
        c->id = i + 1;
        c->slot = i;
        c->speed = g_speed_list[pick];
        c->status = CAR_WAITING;
        c->next_pit = g_pit_every;
        c->speed_factor = 1.0;
        c->boost_zone_used = -1;
        g_shadow_pos[i] = 0.0;

        if (pthread_cond_init(&g_turn_cv[i], NULL) != 0)
            die("cannot initialise condition variable for car %d", i + 1);
    }

    print_configuration();

    {
        struct sigaction sa;

        memset(&sa, 0, sizeof sa);
        sa.sa_handler = on_sigint;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = 0;            /* no SA_RESTART: an interrupted sleep ends */
        if (sigaction(SIGINT, &sa, NULL) != 0)
            die("cannot install the SIGINT handler: %s", strerror(errno));
    }
    if (g_animate)
        printf("\033[?25l");

    /* ---- the weather thread, started before the race ---- */
    if (g_weather_period_ms > 0) {
        int err = pthread_create(&g_weather_thread, NULL, weather_thread, NULL);
        if (err != 0) {
            fprintf(stderr, "error: cannot create the weather thread: %s\n",
                    strerror(err));
            g_weather_period_ms = 0;    /* carry on without weather */
        } else {
            g_weather_started = 1;
        }
    }

    /* ---- start the car threads ---- */
    for (int i = 0; i < g_num_cars; i++) {
        int err = pthread_create(&g_cars[i].thread, NULL, car_thread, &g_cars[i]);
        if (err != 0) {
            fprintf(stderr, "error: cannot create thread for car %d: %s\n",
                    g_cars[i].id, strerror(err));
            g_num_cars = i;
            rc = EXIT_FAILURE;
            break;
        }
        g_cars[i].started = 1;
    }

    printf("\n Race starts: %d cars, %.2f units to the finish line\n",
           g_num_cars, g_track);

    if (rc == EXIT_SUCCESS) {
        run_race();
    } else {
        /* Release whatever did start, so the joins cannot block. */
        pthread_mutex_lock(&g_mutex);
        g_state = RACE_STOPPED;
        for (int i = 0; i < g_num_cars; i++)
            pthread_cond_broadcast(&g_turn_cv[i]);
        pthread_cond_broadcast(&g_done_cv);
        pthread_cond_broadcast(&g_weather_request_cv);
        pthread_cond_broadcast(&g_weather_done_cv);
        pthread_mutex_unlock(&g_mutex);
    }

    /* ---- join every thread ---- */
    for (int i = 0; i < g_num_cars; i++) {
        if (!g_cars[i].started)
            continue;
        if (pthread_join(g_cars[i].thread, NULL) == 0)
            cars_joined++;
        else
            fprintf(stderr, "error: pthread_join failed for car %d\n", g_cars[i].id);
    }
    if (g_weather_started) {
        if (pthread_join(g_weather_thread, NULL) == 0)
            weather_joined = 1;
        else
            fprintf(stderr, "error: pthread_join failed for the weather thread\n");
    }

    /* ---- release the synchronisation resources ---- */
    for (int i = 0; i < g_num_cars; i++)
        pthread_cond_destroy(&g_turn_cv[i]);
    pthread_cond_destroy(&g_done_cv);
    pthread_cond_destroy(&g_weather_request_cv);
    pthread_cond_destroy(&g_weather_done_cv);
    pthread_mutex_destroy(&g_mutex);

    if (g_animate)
        printf("\033[?25h");

    printf("\n  all %d car threads joined (%d weather thread),"
           " condition variables and mutex destroyed\n",
           cars_joined, weather_joined);

    print_final_report(cars_joined, weather_joined);

    return rc;
}
