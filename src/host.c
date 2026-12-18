#define _POSIX_C_SOURCE 200809L
#include "run.h"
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

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--verify")) return verify();
    if (argc != 1) return 2;
    puts("repeat,mode,init_ns,logic_p50_ns,logic_p95_ns,frame_p50_ns,frame_p95_ns,lua_peak_bytes,digest");
    for (unsigned rep = 0; rep < 6; rep++)
        for (unsigned m = 0; m < MODES; m++)
            if (measure((Mode)((m + rep) % MODES), rep)) return 1;
    return 0;
}
