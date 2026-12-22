#define _POSIX_C_SOURCE 200809L
#include "run.h"
#include "pursuit.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) exit(2);
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static int verify(void) {
    Run runs[MODES];
    uint8_t frames[MODES][PIXELS_BYTES];
    for (Mode m = NATIVE; m < MODES; m++)
        if (!begin(&runs[m], m)) return 1;
    for (unsigned tick = 0; tick < WARMUP + SAMPLES; tick++) {
        for (Mode m = NATIVE; m < MODES; m++) {
            if (!prepare(&runs[m], tick)) return 1;
            if (m == LUA_EXPORT) {
                // Missing either coordinate write must fail even for still actors.
                for (int i = 0; i < ACTORS; i++) {
                    runs[m].world.actors[i].x = -1;
                    runs[m].world.actors[i].y = -1;
                }
            }
            if (!step(&runs[m], tick)) return 1;
            World *w = &runs[m].world;
            for (int i = 0; i < ACTORS; i++) {
                if ((unsigned)w->actors[i].x >= WIDTH ||
                    (unsigned)w->actors[i].y >= HEIGHT) return 1;
            }
            finish_frame(w, frames[m]);
            if (memcmp(w, &runs[NATIVE].world, sizeof *w) ||
                memcmp(frames[m], frames[NATIVE], PIXELS_BYTES)) {
                fprintf(stderr, "%s diverged at tick %u\n", name(m), tick);
                return 1;
            }
        }
    }
    printf("identical_frames=%u hits=%u digest=%08" PRIx32 "\n",
           WARMUP + SAMPLES, runs[0].world.hits, digest(&runs[0].world, frames[0]));
    for (Mode m = NATIVE; m < MODES; m++) {
        lua_end(&runs[m].lua);
        if (runs[m].lua.live) return 1;
    }
    return 0;
}

static int compare(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

static int measure(Mode mode, unsigned rep) {
    uint8_t pixels[PIXELS_BYTES];
    uint64_t logic[SAMPLES], frame[SAMPLES];
    Run r;
    uint64_t start = ns();
    if (!begin(&r, mode)) return 1;
    uint64_t init = ns() - start;
    for (unsigned tick = 0; tick < WARMUP + SAMPLES; tick++) {
        if (!prepare(&r, tick)) return 1;
        uint64_t a = ns();
        if (!step(&r, tick)) return 1;
        uint64_t b = ns();
        finish_frame(&r.world, pixels);
        uint64_t c = ns();
        if (tick >= WARMUP) {
            logic[tick - WARMUP] = b - a;
            frame[tick - WARMUP] = c - a;
        }
    }
    qsort(logic, SAMPLES, sizeof *logic, compare);
    qsort(frame, SAMPLES, sizeof *frame, compare);
    printf("%u,%s,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
           ",%" PRIu64 ",%zu,%08" PRIx32 "\n",
           rep, name(mode), init, logic[SAMPLES/2-1], logic[SAMPLES*95/100-1],
           frame[SAMPLES/2-1], frame[SAMPLES*95/100-1], r.lua.peak,
           digest(&r.world, pixels));
    lua_end(&r.lua);
    return r.lua.live != 0;
}

static int verify_arena(void) {
    Pursuit runs[AI_MODES];
    uint8_t frames[AI_MODES][PIXELS_BYTES];
    for (Backend b = AI_C; b < AI_MODES; b++)
        if (!pursuit_begin(&runs[b], b)) return 1;
    for (unsigned tick = 0; tick < ARENA_WARMUP + ARENA_SAMPLES; tick++) {
        for (Backend b = AI_C; b < AI_MODES; b++) {
            Pursuit *p = &runs[b];
            if (!pursue(p, tick)) return 1;
            sync_arena(p);
            arena_draw(&p->arena, frames[b]);
            p->hash = arena_hash(p->hash, &p->arena);
            if (memcmp(&p->arena, &runs[0].arena, sizeof(Arena)) ||
                memcmp(frames[b], frames[0], PIXELS_BYTES)) {
                fprintf(stderr, "%s diverged at tick %u\n", ai_name(b), tick);
                return 1;
            }
        }
    }
    unsigned spawns = 0;
    for (int i = 0; i < ENEMIES; i++) spawns += runs[0].arena.slots[i][3];
    for (Backend b = AI_C; b < AI_MODES; b++) {
        lua_end(&runs[b].lua);
        if (runs[b].lua.live || runs[b].hash != AI_DIGEST) return 1;
    }
    printf("arena_frames=%u spawns=%u digest=%08" PRIx32 "\n",
           ARENA_WARMUP + ARENA_SAMPLES, spawns, runs[0].hash);
    return 0;
}

static int measure_arena(Backend b, unsigned rep) {
    Pursuit p;
    uint8_t pixels[PIXELS_BYTES];
    uint64_t times[4][ARENA_SAMPLES];
    uint64_t start = ns();
    if (!pursuit_begin(&p, b)) return 1;
    uint64_t init = ns() - start;
    for (unsigned tick = 0; tick < ARENA_WARMUP + ARENA_SAMPLES; tick++) {
        uint64_t empty = ns();
        uint64_t a = ns();
        if (!pursue(&p, tick)) return 1;
        uint64_t logic = ns();
        sync_arena(&p);
        uint64_t sync = ns();
        arena_draw(&p.arena, pixels);
        uint64_t end = ns();
        p.hash = arena_hash(p.hash, &p.arena);
        if (tick >= ARENA_WARMUP) {
            unsigned i = tick - ARENA_WARMUP;
            times[0][i] = a - empty;
            times[1][i] = logic - a;
            times[2][i] = sync - logic;
            times[3][i] = end - a;
        }
    }
    printf("%u,%s,%" PRIu64, rep, ai_name(b), init);
    for (int j = 0; j < 4; j++) {
        uint64_t *v = times[j];
        qsort(v, ARENA_SAMPLES, sizeof *v, compare);
        printf(",%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64,
               v[ARENA_SAMPLES/2-1], v[ARENA_SAMPLES*95/100-1],
               v[ARENA_SAMPLES*99/100-1], v[ARENA_SAMPLES-1]);
    }
    printf(",%zu,%08" PRIx32 "\n", p.lua.peak, p.hash);
    lua_end(&p.lua);
    return p.lua.live || p.hash != AI_DIGEST;
}

static int bench_arena(void) {
    printf("repeat,mode,init_ns");
    const char *keys[] = {"empty", "logic", "sync", "frame"};
    for (int i = 0; i < 4; i++)
        printf(",%s_p50_ns,%s_p95_ns,%s_p99_ns,%s_max_ns", keys[i], keys[i], keys[i], keys[i]);
    puts(",lua_peak_bytes,digest");
    for (unsigned rep = 0; rep < 6; rep++)
        for (unsigned b = 0; b < AI_MODES; b++)
            if (measure_arena((Backend)((b + rep) % AI_MODES), rep)) return 1;
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--verify")) return verify();
    if (argc == 2 && !strcmp(argv[1], "--verify-arena")) return verify_arena();
    if (argc == 2 && !strcmp(argv[1], "--arena")) return bench_arena();
    if (argc != 1) return 2;
    puts("repeat,mode,init_ns,logic_p50_ns,logic_p95_ns,frame_p50_ns,frame_p95_ns,lua_peak_bytes,digest");
    for (unsigned rep = 0; rep < 6; rep++)
        for (unsigned m = 0; m < MODES; m++)
            if (measure((Mode)((m + rep) % MODES), rep)) return 1;
    return 0;
}
