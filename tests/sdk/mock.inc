// Linux smoke test for the packaged simulator module. No timing claims.
#define _GNU_SOURCE
#include "pd_api.h"
#include "bench/run.h"
#include "ink.h"
#include "../games/starter.h"
#include "bench/pursuit.h"
#include "tide.h"
#include <assert.h>
#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
static int shorten,interrupt;
#include "save_pd_mock.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "catalog_http.h"

static PDCallbackFunction *callback;
static uint8_t pixels[PIXELS_BYTES];
static int ok, logs, fake_font, closed, lines, failure, done;
static FILE *recording;
static PDButtons press, held;
static int docked, disabled, notes, live;
static int reduce_flashing(void) { return 0; }
static int is_docked(void) { return docked; }
static float degrees = 90;
static float angle(void) { return degrees; }
static int mute(int flag) { int old = disabled; disabled = flag; return old; }
typedef struct { float hz,volume,length; } Note;
static Note last_note;
static int triangle;
static PDSynth *make_synth(void) {
    triangle=0;
    assert(!live);
    live = 1;
    return (PDSynth *)&live;
}
static void free_synth(PDSynth *s) { assert(live && s == (PDSynth *)&live); live = 0; }
static void waveform(PDSynth *s, SoundWaveform wave) { assert(s && live && wave == kWaveformTriangle); triangle=1; }
static void note(PDSynth *s, float hz, float vol, float len, uint32_t when) {
    assert(s && live && triangle && hz > 0 && vol > 0 && len > 0 && !when);
    last_note=(Note){hz,vol,len};
    notes++;
}
static void tap(PDButtons button) {
    press = button;
    assert(callback(NULL) == 1);
}
static void benchmarks(void) {
    tap(kButtonB);
    tap(kButtonUp);
    tap(kButtonA);
}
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

// Read the actual 5x7 result digits rendered by the packaged module.
static void expect_digit(int x, int value) {
    static const unsigned digits[][5] = {
        [0]={62,81,73,69,62}, [2]={98,81,73,73,70},
        [4]={24,20,18,127,16}, [5]={39,69,69,69,57}
    };
    for (int i=0;i<5;i++) for (int j=0;j<7;j++) {
        unsigned mask = 128u >> ((x+i)%8);
        int white = !!(pixels[(155+j)*STRIDE+(x+i)/8] & mask);
        assert(white == !!(digits[value][i] & (1u<<j)));
    }
}

static FILE *usb;
static int offline,revision,usage_scans,replaced_game;
static const char *usage_line,*catalog_case,*library_case;
static int sungrid_offline;
static const char *relay_stage,*recovery,*manage_case;
static const char *axis_path, *axis_name;
enum { RICOCHET_ONLY=2, TEMPO_ONLY };
static int mounted, broken, opened, handles;
static int folder(const char *name) {
    assert(!strcmp(name,"Cartridges"));
    return 0;
}
static int list_games(const char *path,void (*found)(const char *,void *),void *ud,int hidden) {
    assert(!strcmp(path,"Cartridges") && !hidden);
    if (offline) {
        DIR *dir=opendir(path);
        assert(dir);
        struct dirent *entry;
        while ((entry=readdir(dir))) if (entry->d_name[0]!='.') found(entry->d_name,ud);
        assert(!closedir(dir));
    } else if (axis_path) found(axis_name,ud);
    else if (mounted==RICOCHET_ONLY) found("ricochet-1.crank",ud);
    else if (mounted==TEMPO_ONLY) found("tempo-1.crank",ud);
    else if (mounted) {
        found("skywire-1.crank",ud);
        found("notes.txt",ud);
        found("../fake-1.crank",ud);
        found("missing-1.crank",ud);
        found("ricochet-1.crank",ud);
    }
    return 0;
}
static int read_game(SDFile *file,void *buf,unsigned size) {
    assert(file==usb);
    if (broken==2) return -1;
    // Force partial reads.
    return (int)fread(buf,1,size>73 ? 73 : size,usb);
}

static SDFile *open_file(const char *file, FileOptions option) {
    if (option==kFileReadData) {
        assert(!usb && mounted);
        if (!strcmp(file,"Cartridges/missing-1.crank") || broken==1) return NULL;
        if (offline) {
            assert(!strcmp(file,"Cartridges/undertow-2.crank") ||
                   !strncmp(file,"Cartridges/probe",16) || !strcmp(file,"Cartridges/sungrid-1.crank") ||
                   (relay_stage && !strncmp(file,"Cartridges/relay-",17)) ||
                   (revision==2 && !strcmp(file,"Cartridges/ricochet-2.crank")) ||
                   !strcmp(file,"Cartridges/skywire-1.crank") ||
                   !strcmp(file,"Cartridges/ricochet-1.crank"));
            // Simulate a USB change after discovery, before confirmation.
            int replaced=manage_case && !strcmp(manage_case,"changed") && opened==2;
            usb=fopen(replaced ? "replacement" : file,"rb");
        } else if (axis_path) {
            assert(!strncmp(file,"Cartridges/",11) && !strcmp(file+11,axis_name));
            usb=fopen(axis_path,"rb");
        } else if (mounted==TEMPO_ONLY) {
            assert(!strcmp(file,"Cartridges/tempo-1.crank"));
            usb=fopen("build/tempo-1.crank","rb");
        } else if (mounted==RICOCHET_ONLY) {
            assert(!strcmp(file,"Cartridges/ricochet-1.crank"));
            usb=fopen("build/ricochet-1.crank","rb");
        } else {
            int sky=!strcmp(file,"Cartridges/skywire-1.crank");
            assert(sky || !strcmp(file,"Cartridges/ricochet-1.crank"));
            if (opened==2) assert(sky);
            if (opened==3) assert(!sky);
            usb=fopen(sky ? "build/skywire-1.crank" : "build/ricochet-1.crank","rb");
        }
        assert(usb);
        opened++;
        handles++;
        return usb;
    }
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
    if (file==usb) {
        assert(!fclose(usb));
        usb=NULL;
        handles--;
        return 0;
    }
    assert(file == &lines);
    assert(fclose(recording) == 0);
    closed++;
    return 0;
}

static void install(PDCallbackFunction *fn, void *ud) { assert(!ud); callback = fn; }
static void refresh(float rate) { assert(rate == 0 || rate == 50); }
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
static int memory_log, memory_step;
static void logline(const char *fmt, ...) {
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (memory_log && !strncmp(buf,"cart-lua ",9)) {
        const char *phases[]={"entry","active","exit"};
        if (!memory_step) assert(!strcmp(buf,"cart-lua idle no-session"));
        else if (memory_step==4) assert(!strcmp(buf,"cart-lua closed live_bytes=0"));
        else {
            char phase[16];
            unsigned current,peak;
            assert(memory_step<=3);
            assert(sscanf(buf,"cart-lua %15s ricochet live_bytes=%u peak_bytes=%u",
                          phase,&current,&peak)==3);
            assert(!strcmp(phase,phases[memory_step-1]) && current && peak>=current);
        }
        puts(buf);
        memory_step++;
    }
    if (strstr(buf, "hash=d23973d1") || strstr(buf, "hash=7f24e21b")) logs++;
}

// Match a black-backed prompt in the actual SDK framebuffer.
static void expect_prompt(int x,int y,const char *label,int scale) {
    uint8_t reference[PIXELS_BYTES];
    canvas(reference,0);
    int width=((int)strlen(label)*6-1)*scale;
    if (x<0) x=(WIDTH-width)/2;
    text(x,y,label,scale,1);
    for (int row=y;row<y+7*scale;row++)
        for (int col=x;col<x+width;col++) {
            int pos=row*STRIDE+col/8;
            if ((pixels[pos]^reference[pos]) & (128>>(col%8))) {
                fprintf(stderr,"Expected %s at %d,%d, mismatch at %d,%d (clock %u)\n",
                        label,x,y,col,row,now);
                exit(1);
            }
        }
}
