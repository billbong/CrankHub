// Linux smoke test for the packaged simulator module. No timing claims.
#define _GNU_SOURCE
#include "pd_api.h"
#include "world.h"
#include <assert.h>
#include <dlfcn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static PDCallbackFunction *callback;
static uint8_t pixels[PIXELS_BYTES];
static int ok, logs, fake_font;

static void install(PDCallbackFunction *fn, void *ud) { assert(!ud); callback = fn; }
static void refresh(float rate) { assert(rate == 0); }
static void reset_timer(void) {}
static float timer(void) { return 0.00001f; }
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
    if (strstr(text, " OK")) ok++;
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
    if (strstr(buf, "hash=d23973d1")) logs++;
}

int main(void) {
    struct playdate_sys sys = {.realloc=realloc, .formatString=format, .error=fail,
        .setUpdateCallback=install, .logToConsole=logline,
        .getElapsedTime=timer, .resetElapsedTime=reset_timer};
    struct playdate_display display = {.setRefreshRate=refresh};
    struct playdate_graphics gfx = {.clear=clear, .loadFont=load, .setFont=font,
        .drawText=draw, .getFrame=get_frame, .markUpdatedRows=mark};
    PlaydateAPI api = {.system=&sys, .display=&display, .graphics=&gfx};
    void *lib = dlopen("./device/CrankBench.pdx/pdex.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    int (*event)(PlaydateAPI *, PDSystemEvent, uint32_t) = dlsym(lib, "eventHandlerShim");
    assert(event);
    for (int pass = 1; pass <= 2; pass++) {
        event(&api, kEventInit, 0);
        assert(callback);
        for (int i = 0; i < 3 * (WARMUP + SAMPLES); i++) assert(callback(NULL) == 1);
        assert(callback(NULL) == 0 && ok == pass * 3 && logs == pass * 3);
        event(&api, kEventTerminate, 0);
    }
    dlclose(lib);
    puts("Packaged Linux module passed twice with mock SDK callbacks");
}
