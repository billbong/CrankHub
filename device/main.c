#include "pd_api.h"
#include "run.h"
#include "tide.h"
#include "pursuit.h"
#include <stdlib.h>
#include <string.h>

enum { MOTION_STEPS = 4, CASES = MODES + AI_MODES, METRICS = 5 };
enum { EMPTY, LOGIC, SYNC, FRAME, GAP };
_Static_assert(SAMPLES % MOTION_STEPS == 0 && WARMUP % MOTION_STEPS == 0,
               "Whole updates per motion case required");
_Static_assert((int)ARENA_SAMPLES <= (int)SAMPLES, "Increase sample storage");

typedef struct { unsigned p50, p95, p99, max; } Stats;
typedef struct { unsigned init, peak; uint32_t hash; Stats metric[METRICS]; } Result;

static PlaydateAPI *pd;
static union { Run motion; Pursuit ai; } run;
static unsigned tick, previous_ms;
static int index_now, motion_page, saved;
static unsigned samples[METRICS][SAMPLES];
static Result results[CASES];
static LCDFont *font;
static const char *const titles[CASES] = {
    "C", "VM", "Lua", "VM batch", "Lua batch", "Lua copy", "C", "VM", "Lua"
};

#if TARGET_PLAYDATE
void abort(void) {
    pd->system->error("Unprotected Lua failure");
    for (;;) {}
}
#endif

static const char *key(int i) {
    return i < MODES ? name((Mode)i) : ai_name((Backend)(i - MODES));
}

static LuaMove *active_lua(void) {
    return index_now < MODES ? &run.motion.lua : &run.ai.lua;
}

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

#define COL(m, unit) #m "_p50_" #unit "," #m "_p95_" #unit "," #m "_p99_" #unit "," #m "_max_" #unit ","
#define VAL(m) r.metric[m].p50, r.metric[m].p95, r.metric[m].p99, r.metric[m].max
#define FOUR "%u,%u,%u,%u,"
static int save_report(void) {
    SDFile *file = pd->file->open("bench-" CRANK_VERSION ".csv", kFileWrite);
    if (!file) return 0;
    int ok = write_line(file, "mode,init_us," COL(empty,us) COL(logic,us) COL(sync,us)
                        COL(frame,us) COL(gap,ms) "lua_peak_bytes,digest\n");
    for (int i = 0; ok && i < CASES; i++) {
        Result r = results[i];
        char *line = NULL;
        pd->system->formatString(&line, "%s,%u," FOUR FOUR FOUR FOUR FOUR "%u,%08x\n",
            key(i), r.init, VAL(EMPTY), VAL(LOGIC), VAL(SYNC), VAL(FRAME), VAL(GAP),
            r.peak, (unsigned)r.hash);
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

static int matches(int i) {
    return results[i].hash == (i < MODES ? UINT32_C(0xd23973d1) : AI_DIGEST);
}

static void summary(void) {
    pd->graphics->clear(kColorWhite);
    label(motion_page ? "Motion   /   p50 & p95 in us" :
          "Pursuit   /   p50 & p99 in us", 8, 3);
    label("v" CRANK_VERSION, 315, 3);
    label("Mode", 8, 32);
    label("Logic", 107, 32);
    label("Frame", 227, 32);
    int first = motion_page ? 0 : MODES;
    int end = motion_page ? MODES : CASES;
    for (int i = first; i < end; i++) {
        Result *r = &results[i];
        int y = 58 + (i - first) * (motion_page ? 25 : 31);
        Stats logic = r->metric[LOGIC], frame = r->metric[FRAME];
        label(titles[i], 8, y);
        pair(logic.p50, motion_page ? logic.p95 : logic.p99, 107, y);
        pair(frame.p50, motion_page ? frame.p95 : frame.p99, 227, y);
        label(matches(i) ? "OK" : "FAIL", 350, y);
    }
    if (!motion_page) {
        int ok = 1;
        for (int i = 0; i < MODES; i++) ok &= matches(i);
        label(ok ? "Motion  6/6 OK" : "Motion  FAIL", 8, 158);
        label(saved ? "CSV saved" : "CSV write failed", 227, 158);
    }
    label(motion_page ? "A   /   Pursuit results" : "A   /   Motion results", 8, 212);
}

static void report(uint8_t *pixels, unsigned count, unsigned steps) {
    Result *r = &results[index_now];
    r->hash = index_now < MODES ? digest(&run.motion.world, pixels) : run.ai.hash;
    for (int m = 0; m < METRICS; m++) {
        unsigned n = m == GAP ? count / steps : count;
        unsigned *v = samples[m];
        qsort(v, n, sizeof *v, compare);
        r->metric[m] = (Stats){v[n/2-1], v[n*95/100-1], v[n*99/100-1], v[n-1]};
    }
    LuaMove *lua = active_lua();
    r->peak = (unsigned)lua->peak;
    pd->system->logToConsole("CrankBench %s hash=%08x", key(index_now), (unsigned)r->hash);
    lua_end(lua);
    if (lua->live) pd->system->error("Lua allocation imbalance");
}

static void progress(uint8_t *pixels) {
    unsigned part = index_now < MODES ? WARMUP + SAMPLES : ARENA_WARMUP + ARENA_SAMPLES;
    unsigned filled = 50u * (index_now * part + tick) / (CASES * part);
    memset(pixels, 0xff, STRIDE * 32);
    for (int y = 26; y < 31; y++) memset(pixels + y * STRIDE, 0, filled);
    label(index_now < MODES ? "Motion" : "Pursuit", 8, 2);
    label(titles[index_now], 140, 2);
    label("v" CRANK_VERSION, 315, 2);
}

static int benchmark_update(PDButtons pushed) {
    if (index_now == CASES) {
        if (!(pushed & kButtonA)) return 0;
        motion_page = !motion_page;
        pd->graphics->setFont(font);
        summary();
        return 1;
    }
    unsigned now = pd->system->getCurrentTimeMilliseconds();
    unsigned gap = now - previous_ms;
    previous_ms = now;
    int ai = index_now >= MODES;
    unsigned steps = ai ? 1 : MOTION_STEPS;
    unsigned warmup = ai ? ARENA_WARMUP : WARMUP;
    unsigned count = ai ? ARENA_SAMPLES : SAMPLES;
    if (!tick) {
        pd->system->resetElapsedTime();
        int ready = ai ? pursuit_begin(&run.ai, (Backend)(index_now - MODES))
                       : begin(&run.motion, (Mode)index_now);
        if (!ready) pd->system->error("Init failed");
        results[index_now].init = micros();
    }
    if (tick >= warmup) samples[GAP][(tick - warmup)/steps] = gap;
    uint8_t *pixels = pd->graphics->getFrame();
    for (unsigned i = 0; i < steps; i++, tick++) {
        if (!ai && !prepare(&run.motion, tick)) pd->system->error("Prepare failed");
        pd->system->resetElapsedTime();
        unsigned empty = micros();
        pd->system->resetElapsedTime();
        int success = ai ? pursue(&run.ai, tick) : step(&run.motion, tick);
        if (!success) pd->system->error("Step failed");
        unsigned logic = micros();
        unsigned sync = 0;
        if (ai) {
            sync_arena(&run.ai);
            unsigned after = micros();
            sync = after >= logic ? after - logic : 0;
            arena_draw(&run.ai.arena, pixels);
        } else {
            finish_frame(&run.motion.world, pixels);
        }
        unsigned total = micros();
        if (ai) run.ai.hash = arena_hash(run.ai.hash, &run.ai.arena);
        if (tick >= warmup) {
            unsigned n = tick - warmup;
            samples[EMPTY][n] = empty;
            samples[LOGIC][n] = logic;
            samples[SYNC][n] = sync;
            samples[FRAME][n] = total;
        }
    }
    pd->graphics->setFont(font);
    if (tick == warmup + count) {
        report(pixels, count, steps);
        tick = 0;
        if (++index_now == CASES) {
            saved = save_report();
            summary();
        }
    }
    if (index_now < CASES) progress(pixels);
    pd->graphics->markUpdatedRows(0, HEIGHT - 1);
    return 1;
}

static enum { TITLE, GAME, BENCH } view;
static Tide game;
static PDSynth *synth;
static int crank_sounds;
static unsigned title_time, scene_ms;
typedef struct {
    unsigned last, pending, frames, elapsed, window_ms, window_count;
    int running;
} Clock;
static Clock clock_state;

static void leave(void) {
    if (view == BENCH && tick && index_now < CASES) lua_end(active_lua());
    if (view == GAME) {
        tide_stop(&game);
        if (game.script.live) pd->system->error("Blacktide Lua allocation imbalance");
        if (synth) pd->sound->synth->freeSynth(synth);
        synth = NULL;
        pd->system->setCrankSoundsDisabled(crank_sounds);
    }
    view = TITLE;
    pd->display->setRefreshRate(50);
}

static void launch(void) {
    unsigned now = pd->system->getCurrentTimeMilliseconds();
    if (view == GAME) tide_stop(&game);
    else {
        crank_sounds = pd->system->setCrankSoundsDisabled(1);
        synth = pd->sound->synth->newSynth();
        if (synth) pd->sound->synth->setWaveform(synth,kWaveformTriangle);
    }
    view = GAME;
    if (!tide_start(&game,now)) {
        leave();
        return;
    }
    clock_state = (Clock){0};
}

static void play(Cue sound) {
    static const float hz[] = {0, 174, 587, 784, 110, 82, 1047};
    static const float length[] = {0, .018f, .046f, .12f, .18f, .14f, .22f};
    if (sound && synth)
        pd->sound->synth->playNote(synth,hz[sound],sound == FIRE ? .09f : .32f,length[sound],0);
}

// Measure actual callback spacing, independently of simulation catch-up.
static void measure(Clock *c, unsigned gap) {
    c->frames++;
    c->elapsed += gap;
    c->window_count++;
    c->window_ms += gap;
    if (gap > game.max_ms) game.max_ms = gap;
    if (c->window_ms >= 1000) {
        unsigned fps = (1000*c->window_count+c->window_ms/2)/c->window_ms;
        if (!game.low_fps || fps < game.low_fps) game.low_fps = fps;
        c->window_count = c->window_ms = 0;
    }
    if (c->elapsed) game.avg_fps = (1000*c->frames+c->elapsed/2)/c->elapsed;
}

static void sail(PDButtons held, PDButtons pushed, int docked) {
    Clock *c = &clock_state;
    unsigned now = pd->system->getCurrentTimeMilliseconds();
    if (game.scene == REFIT && now-scene_ms >= 200 && (pushed & (kButtonLeft|kButtonRight))) {
        tide_refit(&game,!!(pushed & kButtonRight));
        play(REPAIR);
    }
    if (docked || game.scene != SAIL) {
        c->running = 0;
        return;
    }
    if (!c->running) {
        c->last = now;
        c->running = 1;
        return;
    }
    unsigned gap = now-c->last;
    c->last = now;
    measure(c,gap);
    c->pending += gap > 80 ? 80 : gap;
    int dx = !!(held & kButtonRight) - !!(held & kButtonLeft);
    int dy = !!(held & kButtonDown) - !!(held & kButtonUp);
    float angle = pd->system->getCrankAngle();
    Cue sound = SILENT;
    while (c->pending >= 20 && game.scene == SAIL) {
        tide_tick(&game,dx,dy,angle);
        c->pending -= 20;
        if (game.cue > sound) sound = game.cue;
    }
    if (game.scene != SAIL) {
        scene_ms = now;
        c->running = c->pending = 0;
    }
    play(sound);
}

static int update(void *ud) {
    (void)ud;
    PDButtons held, pushed, released;
    pd->system->getButtonState(&held,&pushed,&released);
    if (view == TITLE) {
        if (pushed & kButtonB) {
            view = BENCH;
            index_now = motion_page = tick = 0;
            pd->display->setRefreshRate(0);
            return 1;
        }
        if (pushed & kButtonA) launch();
    } else if (view == BENCH) {
        if (!(pushed & kButtonB)) return benchmark_update(pushed);
        leave();
    } else if (game.scene != SAIL || pd->system->isCrankDocked()) {
        if (pushed & kButtonB) leave();
        else if (game.scene != REFIT && (pushed & kButtonA) && game.scene != SAIL) launch();
    }
    if (view == GAME) {
        int docked = pd->system->isCrankDocked();
        sail(held,pushed,docked);
        tide_draw(&game,pd->graphics->getFrame(),docked);
    } else {
        tide_title(pd->graphics->getFrame(),title_time++);
    }
    pd->graphics->markUpdatedRows(0,HEIGHT-1);
    return 1;
}

int eventHandler(PlaydateAPI *api, PDSystemEvent event, uint32_t arg) {
    (void)arg;
    if (event == kEventInit) {
        pd = api;
        view = TITLE;
        const char *err = NULL;
        font = pd->graphics->loadFont("/System/Fonts/Asheville-Sans-14-Bold.pft", &err);
        if (!font) pd->system->error("Font load failed: %s", err);
        pd->display->setRefreshRate(50);
        pd->system->setUpdateCallback(update, NULL);
    } else if (event == kEventResume || event == kEventUnlock) {
        clock_state.running = 0;
    } else if (event == kEventTerminate) {
        leave();
    }
    return 0;
}
