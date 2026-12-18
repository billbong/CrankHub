#include "pd_api.h"
#include "run.h"
#include <stdlib.h>
#include <string.h>

static PlaydateAPI *pd;
static Run run;
static unsigned tick;
static Mode mode;
static unsigned logic[SAMPLES], frame[SAMPLES];
static char *rows[MODES];
static LCDFont *font;

#if TARGET_PLAYDATE
// Newlib abort needs process services that are unavailable on Playdate.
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

static void label(const char *text, int y) {
    pd->graphics->drawText(text, strlen(text), kASCIIEncoding, 10, y);
}

static void results(void) {
    pd->graphics->clear(kColorWhite);
    pd->graphics->setFont(font);
    label("CrankBench   |   microseconds", 8);
    label("Mode    Logic p50/95    Frame p50/95", 45);
    for (int i = 0; i < MODES; i++) label(rows[i], 80 + i * 36);
    label("1200 samples per mode", 204);
}

static void report(uint8_t *pixels) {
    uint32_t hash = digest(&run.world, pixels);
    qsort(logic, SAMPLES, sizeof *logic, compare);
    qsort(frame, SAMPLES, sizeof *frame, compare);
    unsigned mid = SAMPLES / 2 - 1, high = SAMPLES * 95 / 100 - 1;
    pd->system->formatString(&rows[mode], "%s   %u/%u     %u/%u   %s",
        name(mode), logic[mid], logic[high], frame[mid], frame[high],
        hash == UINT32_C(0xd23973d1) ? "OK" : "FAIL");
    pd->system->logToConsole("CrankBench %s hash=%08x lua_peak=%u",
        rows[mode], (unsigned)hash, (unsigned)run.lua.peak);
    lua_end(&run.lua);
    if (run.lua.live) pd->system->error("Lua allocation imbalance");
}

static int update(void *ud) {
    (void)ud;
    if (mode == MODES) return 0;
    if (!tick) {
        pd->system->resetElapsedTime();
        if (!begin(&run, mode)) pd->system->error("Init failed");
        unsigned init = micros();
        pd->system->logToConsole("CrankBench %s init_us=%u", name(mode), init);
    }
    uint8_t *pixels = pd->graphics->getFrame();
    pd->system->resetElapsedTime();
    if (!step(&run, tick)) pd->system->error("Step failed");
    unsigned move = micros();
    finish_frame(&run.world, pixels);
    unsigned total = micros();
    if (tick >= WARMUP) {
        logic[tick - WARMUP] = move;
        frame[tick - WARMUP] = total;
    }
    if (++tick == WARMUP + SAMPLES) {
        report(pixels);
        tick = 0;
        if (++mode == MODES) results();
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
        for (int i = 0; i < MODES; i++) {
            if (rows[i]) pd->system->realloc(rows[i], 0);
            rows[i] = NULL;
        }
    }
    return 0;
}
