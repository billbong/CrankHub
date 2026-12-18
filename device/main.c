#include "pd_api.h"
#include "run.h"
#include <stdlib.h>
#include <string.h>

enum { TICKS_PER_UPDATE = 4, TICKS = WARMUP + SAMPLES };
_Static_assert(TICKS % TICKS_PER_UPDATE == 0, "Whole updates per mode required");

typedef struct {
    unsigned init, logic50, logic95, frame50, frame95, peak;
    uint32_t hash;
} Result;
static PlaydateAPI *pd;
static Run run;
static unsigned tick;
static Mode mode;
static unsigned logic[SAMPLES], frame[SAMPLES];
static Result results[MODES];
static LCDFont *font;
static const char *const titles[] = {
    "C", "VM", "Lua", "VM batch", "Lua batch", "Lua copy"
};

#if TARGET_PLAYDATE
void abort(void) {
    pd->system->error("Unprotected Lua failure");
    for (;;) {}
}
#endif

static int compare(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return (x > y) - (x < y);
}

static unsigned micros(void) {
    return (unsigned)(pd->system->getElapsedTime() * 1000000.0f + 0.5f);
}

static void label(const char *text, int x, int y) {
    pd->graphics->drawText(text, strlen(text), kASCIIEncoding, x, y);
}

static int write_line(SDFile *file, const char *text) {
    int size = (int)strlen(text);
    return pd->file->write(file, text, (unsigned)size) == size;
}

static int save_report(void) {
    SDFile *file = pd->file->open("bench-" CRANK_VERSION ".csv", kFileWrite);
    if (!file) return 0;
    int ok = write_line(file, "mode,init_us,logic_p50_us,logic_p95_us,frame_p50_us,"
                              "frame_p95_us,lua_peak_bytes,digest\n");
    for (int i = 0; ok && i < MODES; i++) {
        Result r = results[i];
        char *line = NULL;
        pd->system->formatString(&line, "%s,%u,%u,%u,%u,%u,%u,%08x\n",
            name(i), r.init, r.logic50, r.logic95, r.frame50, r.frame95, r.peak,
            (unsigned)r.hash);
        ok = line && write_line(file, line);
        if (line) pd->system->realloc(line, 0);
    }
    return pd->file->close(file) == 0 && ok;
}

static void pair(unsigned mid, unsigned high, int x, int y) {
    char *value = NULL;
    pd->system->formatString(&value, "%u/%u", mid, high);
    if (value) {
        label(value, x, y);
        pd->system->realloc(value, 0);
    }
}

static void summary(void) {
    int saved = save_report();
    pd->graphics->clear(kColorWhite);
    label("CrankBench " CRANK_VERSION "   /   p50 & p95 in us", 8, 3);
    label("Mode", 8, 32);
    label("Logic", 118, 32);
    label("Frame", 232, 32);
    for (int i = 0; i < MODES; i++) {
        Result r = results[i];
        int y = 58 + i * 25;
        label(titles[i], 8, y);
        pair(r.logic50, r.logic95, 118, y);
        pair(r.frame50, r.frame95, 232, y);
        label(r.hash == UINT32_C(0xd23973d1) ? "OK" : "FAIL", 350, y);
    }
    label(saved ? "Done   /   bench-" CRANK_VERSION ".csv saved" : "Done   /   CSV write failed", 8, 212);
}

static void report(uint8_t *pixels) {
    Result *r = &results[mode];
    r->hash = digest(&run.world, pixels);
    qsort(logic, SAMPLES, sizeof *logic, compare);
    qsort(frame, SAMPLES, sizeof *frame, compare);
    unsigned mid = SAMPLES / 2 - 1, high = SAMPLES * 95 / 100 - 1;
    r->logic50 = logic[mid];
    r->logic95 = logic[high];
    r->frame50 = frame[mid];
    r->frame95 = frame[high];
    r->peak = (unsigned)run.lua.peak;
    pd->system->logToConsole("CrankBench %s hash=%08x logic=%u/%u frame=%u/%u",
        name(mode), (unsigned)r->hash, r->logic50, r->logic95, r->frame50, r->frame95);
    lua_end(&run.lua);
    if (run.lua.live) pd->system->error("Lua allocation imbalance");
}

static int update(void *ud) {
    (void)ud;
    if (mode == MODES) return 0;
    if (!tick) {
        pd->system->resetElapsedTime();
        if (!begin(&run, mode)) pd->system->error("Init failed");
        results[mode].init = micros();
    }
    uint8_t *pixels = pd->graphics->getFrame();
    for (int i = 0; i < TICKS_PER_UPDATE; i++, tick++) {
        if (!prepare(&run, tick)) pd->system->error("Prepare failed");
        pd->system->resetElapsedTime();
        if (!step(&run, tick)) pd->system->error("Step failed");
        unsigned move = micros();
        finish_frame(&run.world, pixels);
        unsigned total = micros();
        if (tick >= WARMUP) {
            logic[tick - WARMUP] = move;
            frame[tick - WARMUP] = total;
        }
    }
    // Draw UI only after timing and the final digest. Each tick clears the buffer.
    pd->graphics->setFont(font);
    if (tick == TICKS) {
        report(pixels);
        tick = 0;
        if (++mode == MODES) summary();
    }
    if (mode != MODES) {
        unsigned filled = 50u * (mode * TICKS + tick) / (MODES * TICKS);
        memset(pixels, 0xff, STRIDE * 32);
        for (int y = 26; y < 31; y++) memset(pixels + y * STRIDE, 0, filled);
        label("CrankBench " CRANK_VERSION, 8, 2);
        label(titles[mode], 245, 2);
    }
    pd->graphics->markUpdatedRows(0, HEIGHT - 1);
    return 1;
}

int eventHandler(PlaydateAPI *api, PDSystemEvent event, uint32_t arg) {
    (void)arg;
    if (event == kEventInit) {
        pd = api;
        mode = NATIVE;
        tick = 0;
        const char *err = NULL;
        font = pd->graphics->loadFont("/System/Fonts/Asheville-Sans-14-Bold.pft", &err);
        if (!font) pd->system->error("Font load failed: %s", err);
        pd->display->setRefreshRate(0);
        pd->system->setUpdateCallback(update, NULL);
    } else if (event == kEventTerminate) {
        lua_end(&run.lua);
    }
    return 0;
}
