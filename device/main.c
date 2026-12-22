#include "pd_api.h"
#include "download.h"
#include "bench/run.h"
#include "arcade.h"
#include "session.h"
#include "save_pd.h"
#include "ink.h"
#include "bench/pursuit.h"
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

static LuaRuntime *active_lua(void) {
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
    LuaRuntime *lua = active_lua();
    r->peak = (unsigned)lua->peak;
    pd->system->logToConsole("CrankHub %s hash=%08x", key(index_now), (unsigned)r->hash);
    lua_end(lua);
    if (lua->live) pd->system->error("Lua allocation imbalance");
}

static void bench_progress(uint8_t *pixels) {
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
    if (index_now < CASES) bench_progress(pixels);
    pd->graphics->markUpdatedRows(0, HEIGHT - 1);
    return 1;
}

static enum { HUB, GAME, BENCH, SHOP } view;
static Arcade arcade;
static Session session;
static PDSynth *synth;
static int crank_sounds;
static PDButtons blocked;

// Browse only data-folder files. The single buffer is reused until a game starts,
// then stays immutable for the entire session, including retries.
static uint8_t bytes[WIRE_MAX+1];
static Package loaded;
// Separate the number of playable IDs from legacy USB copies. Keep a
// bounded snapshot for confirmation and one spare entry during an update.
enum { FILE_LIMIT=64, PREFIX=sizeof "Cartridges/"-1 };
typedef struct {
    char path[PREFIX+NAME_BYTES];
    uint32_t checksum;
    int slot;
} Cartridge;
static Cartridge files[FILE_LIMIT];
static int newest[SLOT_LIMIT],candidates,overflow;

static void collect(const char *name,void *ud) {
    (void)ud;
    size_t n=strlen(name);
    if (n<6 || strcmp(name+n-6,".crank")) return;
    if (!package_name(name)) { arcade.skipped=1; return; }
    if (candidates>=FILE_LIMIT) { overflow=arcade.skipped=1; return; }
    int at=candidates++;
    while (at && strcmp(name,files[at-1].path+PREFIX)<0) {
        files[at]=files[at-1];
        at--;
    }
    files[at]=(Cartridge){.path="Cartridges/",.slot=-1};
    strcat(files[at].path,name);
}

static const char *cart_path(int slot) {
    return files[newest[slot]].path;
}

static int read_package(const char *path) {
    SDFile *f=pd->file->open(path,kFileReadData);
    if (!f) return 0;
    unsigned n=0;
    int count=0;
    while (n<PACKAGE_LIMIT+1) {
        count=pd->file->read(f,bytes+n,PACKAGE_LIMIT+1-n);
        if (count<=0) break;
        n+=(unsigned)count;
    }
    int closed=pd->file->close(f)==0;
    return closed && count==0 && package_parse(&loaded,bytes,n,path+sizeof "Cartridges/"-1);
}

static void discover(void) {
    arcade.count=arcade.skipped=candidates=overflow=0;
    pd->file->mkdir("Cartridges");
    if (pd->file->listfiles("Cartridges",collect,NULL,0)!=0 || overflow) {
        arcade.skipped=1;
        return;
    }
    // Canonical filenames keep equal IDs adjacent, but 10 sorts before 2.
    for (int i=0;i<candidates;i++) {
        Cartridge *f=&files[i];
        if (!read_package(f->path)) { arcade.skipped=1; continue; }
        int slot=arcade.count-1;
        if (slot<0 || strcmp(arcade.covers[slot].id,loaded.cover.id)) {
            if (arcade.count==SLOT_LIMIT) { arcade.skipped=1; continue; }
            slot=arcade.count++;
            arcade.copies[slot]=arcade.total[slot]=0;
        }
        f->slot=slot;
        f->checksum=loaded.cover.checksum;
        unsigned size=HEADER_BYTES+STAMP_BYTES+loaded.length+4;
        arcade.total[slot]+=size;
        arcade.copies[slot]++;
        if (arcade.copies[slot]==1 || loaded.cover.revision>arcade.covers[slot].revision) {
            arcade.covers[slot]=loaded.cover;
            arcade.size[slot]=size;
            newest[slot]=i;
        }
    }
    if (candidates==FILE_LIMIT) arcade.skipped=1; // No room for an incoming revision.
}

// Validate the entire original selection before removing anything. Keep
// the playable version until last so a failed cleanup cannot reveal an old one.
static int remove_copies(int slot) {
    if (slot<0 || slot>=arcade.count || overflow || !pd->file->unlink) return 0;
    for (int i=0;i<candidates;i++) if (files[i].slot==slot) {
        if (!read_package(files[i].path) || loaded.cover.checksum!=files[i].checksum ||
            strcmp(loaded.cover.id,arcade.covers[slot].id)) return 0;
    }
    for (int i=0;i<candidates;i++) if (files[i].slot==slot && i!=newest[slot])
        if (pd->file->unlink(files[i].path,0)!=0) return -1;
    return pd->file->unlink(cart_path(slot),0)==0 ? 1 : -1;
}

static void remove_cartridge(void) {
    int slot=arcade.selected-GAME_COUNT;
    home(&arcade,0);
    int removed=remove_copies(slot);
    if (removed) discover();
    if (!arcade.count) arcade.selected=BLACKTIDE;
    else if (slot>=arcade.count) arcade.selected=GAME_COUNT+arcade.count-1;
    if (removed!=1) arcade.page=REMOVE_ERROR;
}

// Retire the pre-download snapshot only after publication and final readback.
// A failed cleanup leaves the new version playable and all remaining bytes counted.
static void installed(void) {
    const char *name=downloads_name();
    char path[PREFIX+NAME_BYTES]="Cartridges/";
    strcat(path,name);
    int slot=-1;
    for (int i=0;i<arcade.count;i++) {
        size_t n=strlen(arcade.covers[i].id);
        if (!strncmp(name,arcade.covers[i].id,n) && name[n]=='-') slot=i;
    }
    if (slot>=0 && read_package(path) && loaded.cover.revision>arcade.covers[slot].revision &&
        downloads_verified(bytes,HEADER_BYTES+STAMP_BYTES+loaded.length+4))
        remove_copies(slot);
    arcade.selected=BLACKTIDE;
    discover();
    for (int i=0;i<arcade.count;i++)
        if (!strcmp(cart_path(i)+PREFIX,name)) arcade.selected=GAME_COUNT+i;
    if (arcade.selected==BLACKTIDE) home(&arcade,1);
}

static struct {
    const SaveFiles *files;
    SaveBuild build;
    unsigned best,peak,milestone;
    int create,pending,warning,recovered,retry;
} progress;

// Bind only after Lua has initialized and rendered a successful first frame.
static void bind_progress(void) {
    progress.pending=0;
    int index=arcade.selected-GAME_COUNT;
    const SaveFiles *fs=pd_save_official(pd->file,&progress.build,
        cart_path(index)+PREFIX,bytes,HEADER_BYTES+STAMP_BYTES+loaded.length+4);
    if (!fs) {
        if (progress.build.revision) progress.warning=150;
        return;
    }
    SaveResult result=save_activate(fs,&progress.build,&progress.best,&progress.milestone);
    if (result==SAVE_ERROR) {
        progress.warning=150;
        return;
    }
    if (result==SAVE_RECOVERED) progress.recovered=150;
    session.game.lua.milestone=progress.milestone;
    progress.peak=progress.best;
    progress.files=fs;
    progress.create=result==SAVE_MISSING;
}

static void checkpoint(void) {
    if (!progress.files) return;
    unsigned milestone=session.game.lua.milestone;
    if (progress.peak<=progress.best && milestone<=progress.milestone) return;
    if (save_checkpoint(progress.files,&progress.build,progress.peak,milestone,progress.create)) {
        progress.milestone=milestone;
        progress.best=progress.peak;
        progress.create=0;
        progress.warning=progress.retry=0;
    } else {
        progress.warning=150;
        progress.retry=1;
        pd->system->logToConsole("Could not save progress");
    }
}

static int launch(unsigned seed) {
    memset(&progress,0,sizeof progress);
    int index=arcade.selected-GAME_COUNT;
    if (index<0) return session_start(&session,(GameId)arcade.selected,seed);
    if (index>=arcade.count || !read_package(cart_path(index))
        || loaded.cover.checksum!=arcade.covers[index].checksum) return 0;
    progress.pending=session_package(&session,&loaded,seed);
    return progress.pending;
}

static void stop_audio(void) {
    if (synth) pd->sound->synth->freeSynth(synth);
    synth=NULL;
}

static void play(Cue sound) {
    static const float hz[] = {0, 174, 587, 784, 110, 82, 1047};
    static const float length[] = {0, .018f, .046f, .12f, .18f, .14f, .22f};
    if (sound && synth && !arcade.mute)
        pd->sound->synth->playNote(synth,hz[sound],sound==FIRE ? .09f : .32f,length[sound],0);
}

static void start_audio(void) {
    if (synth || arcade.mute) return;
    synth=pd->sound->synth->newSynth();
    if (synth) pd->sound->synth->setWaveform(synth,kWaveformTriangle);
}

#ifdef HUB_LUA_MEMORY
// Only external cartridges use this counter. No polling or logging in normal builds.
static int scored;
static void memory_sample(const char *phase) {
    pd->system->logToConsole("cart-lua %s %s live_bytes=%u peak_bytes=%u",phase,
        session.package->cover.id,(unsigned)session.game.lua.live,(unsigned)session.game.lua.peak);
}
#endif

static void leave(int error) {
    if (view==SHOP) downloads_close();
    if (view==BENCH && tick && index_now<CASES) lua_end(active_lua());
    if (view==GAME) {
#ifdef HUB_LUA_MEMORY
        int cartridge=session.package!=NULL;
        if (cartridge) memory_sample("exit");
#endif
        if (!error) {
            // A result checkpoint already gets its retry here. A first write
            // on clean exit gets one more attempt before teardown.
            int retry=progress.retry;
            checkpoint();
            if (!retry && progress.retry) checkpoint();
        }
        if (!session_close(&session)) pd->system->error("Lua allocation imbalance");
#ifdef HUB_LUA_MEMORY
        else if (cartridge) pd->system->logToConsole("cart-lua closed live_bytes=0");
#endif
        pd->system->setCrankSoundsDisabled(crank_sounds);
    }
    stop_audio();
    view=HUB;
    home(&arcade,error);
    pd->display->setRefreshRate(50);
}

static int direction(PDButtons state,PDButtons negative,PDButtons positive) {
    return !!(state & positive)-!!(state & negative);
}

static int update(void *ud) {
    (void)ud;
    PDButtons held, pushed, released;
    pd->system->getButtonState(&held,&pushed,&released);
    if (view==BENCH) {
        if (!(pushed & kButtonB)) return benchmark_update(pushed);
        leave(0);
        pushed=0;
    }
    blocked &= held;
    PDButtons usable=held & ~blocked;
    Input in={
        .ms=pd->system->getCurrentTimeMilliseconds(),
        .docked=pd->system->isCrankDocked(), .angle=pd->system->getCrankAngle(),
        .dx=direction(usable,kButtonLeft,kButtonRight),
        .dy=direction(usable,kButtonUp,kButtonDown),
        .horizontal=direction(pushed,kButtonLeft,kButtonRight),
        .vertical=direction(pushed,kButtonUp,kButtonDown),
        .a=!!(pushed & kButtonA), .b=!!(pushed & kButtonB)
    };
    if (view==HUB) {
        Page previous_page=arcade.page;
        Action action=browse(&arcade,in);
        if (arcade.page==OPTIONS && previous_page!=OPTIONS) downloads_usage(pd->file,&arcade);
        if (action==REMOVE_CART) remove_cartridge();
        if (action==DOWNLOAD) {
            stop_audio();
            downloads_open(pd,&arcade,bytes);
            in=(Input){.ms=in.ms};
            view=SHOP;
        }
        if (action==BENCHMARK) {
            stop_audio();
            view=BENCH;
            index_now=motion_page=tick=0;
            pd->display->setRefreshRate(0);
            return 1;
        }
        if (action==PLAY) {
            stop_audio();
            blocked=held;
            in.a=in.b=in.dx=in.dy=0;
            view=GAME;
            crank_sounds=pd->system->setCrankSoundsDisabled(1);
            if (!launch(in.ms)) leave(1);
            else start_audio();
#ifdef HUB_LUA_MEMORY
            scored=0;
            if (view==GAME && session.package) memory_sample("entry");
#endif
        } else if (arcade.mute) stop_audio();
        else if (arcade.click) {
            start_audio();
            play(FIRE);
        }
    } else if (view==GAME && in.b) leave(0);
    uint8_t *pixels=pd->graphics->getFrame();
    if (view==SHOP) {
        int result=downloads_frame(in,pixels);
        if (result) {
            leave(0);
            if (result>0) installed();
        }
    }
    if (view==GAME) {
        Cue sound;
        Scene previous=session.phase;
        if (!session_frame(&session,in,pixels,&sound)) leave(1);
        else {
            play(sound);
            if (progress.pending) bind_progress();
            if (progress.files) {
                if ((unsigned)session.score>progress.peak) progress.peak=session.score;
                if (previous==SAIL && session.phase!=SAIL) checkpoint();
                if (session.phase==SAIL && in.docked) {
                    text(166,133,"BEST",1,1);
                    number(198,133,progress.best,6,1,1);
                }
            }
        }
#ifdef HUB_LUA_MEMORY
        if (session.package && !scored && session.score>0) {
            memory_sample("active");
            scored=1;
        }
#endif
    }
    if (view==HUB) arcade_draw(&arcade,pixels);
    if (progress.warning && (view==GAME || (view==HUB && arcade.page!=OPTIONS))) {
        progress.warning--;
        box(98,181,240,22,0);
        text(105,185,"SAVE UNAVAILABLE",2,1);
        text(308,188,"S01",1,1);
    } else if (progress.recovered && view==GAME) {
        progress.recovered--;
        box(44,181,312,22,0);
        centered(185,"BACKUP KEPT   NEW SAVE",2,1);
    }
    pd->graphics->markUpdatedRows(0,HEIGHT-1);
    return 1;
}

int eventHandler(PlaydateAPI *api, PDSystemEvent event, uint32_t arg) {
    (void)arg;
    if (event==kEventInit) {
        pd=api;
        view=HUB;
        blocked=0;
        arcade=(Arcade){.still=pd->system->getReduceFlashing()};
        discover();
        const char *err=NULL;
        font=pd->graphics->loadFont("/System/Fonts/Asheville-Sans-14-Bold.pft",&err);
        if (!font) pd->system->error("Font load failed: %s",err);
        pd->display->setRefreshRate(50);
        pd->system->setUpdateCallback(update,NULL);
#ifdef HUB_LUA_MEMORY
        pd->system->logToConsole("cart-lua idle no-session");
#endif
    } else if (event==kEventResume || event==kEventUnlock) {
        if (view==HUB && arcade.page==MANAGE) arcade.option=0;
        if (view==GAME && progress.retry) checkpoint();
        session_resume(&session);
        arcade.tracking=0;
        arcade.turn=0;
    } else if (event==kEventTerminate) leave(0);
    return 0;
}
