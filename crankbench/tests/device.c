#define _GNU_SOURCE
#include "pd_api.h"
#include "bench/run.h"
#include "ink.h"
#include "bench/pursuit.h"
#include "tide.h"
#include <assert.h>
#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static PDCallbackFunction *callback;
static uint8_t pixels[PIXELS_BYTES];
static int ok, logs, fake_font, closed, lines, failure, done;
static FILE *recording;
static PDButtons press, held;
static unsigned now = UINT32_MAX - 1000, interval = 20;
static unsigned milliseconds(void) {
    now += interval;
    return now;
}
static void buttons(PDButtons *current, PDButtons *pushed, PDButtons *released) {
    *current = held;
    *released = 0;
    *pushed = press;
    press = 0;
}

static SDFile *open_file(const char *file, FileOptions option) {
    assert(!strcmp(file, "bench-" CRANK_VERSION ".csv") && option == kFileWrite);
    recording = fopen(failure ? "build/mock-short.csv" : "build/mock-device.csv", "w");
    assert(recording);
    lines = 0;
    return &lines;
}

static int write_csv(SDFile *file, const void *buf, unsigned len) {
    const char *line = buf;
    assert(file == &lines && len == strlen(line) && line[len-1] == '\n');
    if (!lines) {
        assert(strstr(line, "logic_p50_us") && strstr(line, "digest"));
    } else {
        int row = lines - 1;
        const char *key = row < MODES ? name((Mode)row) : ai_name((Backend)(row - MODES));
        assert(!strncmp(line, key, strlen(key)) && line[strlen(key)] == ',');
        assert(strstr(line, ",10,10,10,10,10,") && strstr(line, ",20,20,20,20,"));
        assert(strstr(line, row < MODES ? ",0,0,0,0,20,20,20,20," : ",10,10,10,10,30,30,30,30,"));
        assert(strstr(line, row < MODES ? ",d23973d1" : ",7f24e21b"));
    }
    lines++;
    if (failure && lines == 3) len--;
    return (int)fwrite(buf, 1, len, recording);
}
static int close_file(SDFile *file) {
    assert(file == &lines);
    assert(fclose(recording) == 0);
    closed++;
    return 0;
}

static void install(PDCallbackFunction *fn, void *ud) { assert(!ud); callback = fn; }
static void refresh(float rate) { assert(rate == 0); }
static unsigned reads;
static void reset_timer(void) { reads = 0; }
static float timer(void) { return ++reads * 0.00001f; }
static uint8_t *get_frame(void) { return pixels; }
static void mark(int a, int b) { assert(a == 0 && b == HEIGHT - 1); }
static void clear(LCDColor c) { assert(c == kColorWhite); }
static LCDFont *load(const char *file, const char **err) {
    (void)file; (void)err;
    return (LCDFont *)&fake_font;
}
static void font(LCDFont *f) { assert(f != NULL); }
static int draw(const void *text, size_t n, PDStringEncoding enc, int x, int y) {
    (void)enc;
    assert(n == strlen(text) && x >= 0 && y >= 0 && y < HEIGHT);
    if (!strcmp(text, "OK")) ok++;
    if (strstr(text, "CSV")) {
        assert(strstr(text, failure ? "write failed" : "saved"));
        done++;
    }
    return 0;
}
static void fail(const char *fmt, ...) { fprintf(stderr, "%s\n", fmt); exit(1); }
static int format(char **out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vasprintf(out, fmt, ap);
    va_end(ap);
    return n;
}
static void logline(const char *fmt, ...) {
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (strstr(buf, "hash=d23973d1") || strstr(buf, "hash=7f24e21b")) logs++;
}

int main(void) {
    struct playdate_sys sys = {.realloc=realloc, .formatString=format, .error=fail,
        .getButtonState=buttons, .getCurrentTimeMilliseconds=milliseconds,
        .setUpdateCallback=install, .logToConsole=logline,
        .getElapsedTime=timer, .resetElapsedTime=reset_timer};
    struct playdate_display display = {.setRefreshRate=refresh};
    struct playdate_graphics gfx = {.clear=clear, .loadFont=load, .setFont=font,
        .drawText=draw, .getFrame=get_frame, .markUpdatedRows=mark};
    struct playdate_file files = {.open=open_file, .write=write_csv, .close=close_file};
    PlaydateAPI api = {.system=&sys,.display=&display,.graphics=&gfx,.file=&files};
    void *lib = dlopen("./crankbench/device/CrankBench.pdx/pdex.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    int (*event)(PlaydateAPI *, PDSystemEvent, uint32_t) = dlsym(lib, "eventHandlerShim");
    assert(event);
    // Abort mid-Lua, then complete a normal run and one with a short write.
    event(&api, kEventInit, 0);
    for (int i = 0; i < 700; i++) assert(callback(NULL) == 1);
    event(&api, kEventTerminate, 0);
    assert(logs == 2 && !closed);
    event(&api,kEventInit,0);
    for (int i=0;i<700;i++) assert(callback(NULL)==1);
    press=kButtonB;
    assert(callback(NULL)==1);
    assert(logs==4 && !closed);
    event(&api,kEventTerminate,0);
    logs = 0;
    for (int pass = 1; pass <= 2; pass++) {
        failure = pass == 2;
        event(&api, kEventInit, 0);
        assert(callback);
        int count = MODES * (WARMUP + SAMPLES) / 4 + AI_MODES * (ARENA_WARMUP + ARENA_SAMPLES);
        for (int i = 0; i < count; i++) assert(callback(NULL) == 1);
        press = kButtonA;
        assert(callback(NULL) == 1);
        assert(callback(NULL) == 0 && ok == pass * (MODES + AI_MODES) && logs == pass * (MODES + AI_MODES));
        assert(closed == pass && done == pass && lines == (failure ? 3 : MODES + AI_MODES + 1));
        event(&api, kEventTerminate, 0);
    }
    dlclose(lib);
    puts("Packaged Linux module passed twice with mock SDK callbacks");
}
