// Linux smoke test for the packaged simulator module. No timing claims.
#define _GNU_SOURCE
#include "pd_api.h"
#include "ink.h"
#include "../games/starter.h"
#include "tide.h"
#include <assert.h>
#include <dlfcn.h>
#include <dirent.h>
#include <unistd.h>
static int shorten,interrupt,showcase;
#include "save_pd_mock.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "catalog_http.h"

static PDCallbackFunction *callback;
static uint8_t pixels[PIXELS_BYTES];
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
static void stop_synth(PDSynth *s) { assert(live && s==(PDSynth *)&live); }
static void free_synth(PDSynth *s) { assert(live && s == (PDSynth *)&live); live = 0; }
static void waveform(PDSynth *s, SoundWaveform wave) { assert(s && live && wave == kWaveformTriangle); triangle=1; }
static void note(PDSynth *s, float hz, float vol, float len, uint32_t when) {
    assert(s && live && triangle && hz > 0 && vol > 0 && len > 0 && !when);
    last_note=(Note){hz,vol,len};
    notes++;
}
#include "stack.inc"
static void tap(PDButtons button) {
    press = button;
    if (limited) limited_frame(); else run_frame();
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
    else if (mounted==RICOCHET_ONLY) found(showcase ? "ricochet-2.crank" : "ricochet-1.crank",ud);
    else if (mounted==TEMPO_ONLY) found("tempo-1.crank",ud);
    else if (mounted) {
        found(showcase ? "skywire-2.crank" : "skywire-1.crank",ud);
        found("notes.txt",ud);
        found("../fake-1.crank",ud);
        found("missing-1.crank",ud);
        found(showcase ? "ricochet-2.crank" : "ricochet-1.crank",ud);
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
            assert((library_case && !strncmp(library_case,"replace-",8) &&
                    !strncmp(file,"Cartridges/",11)) ||
                   !strncmp(file,"Cartridges/lockmere-",20) || !strncmp(file,"Cartridges/lantern-",19) ||
                   !strcmp(file,"Cartridges/raydash-2.crank") || !strcmp(file,"Cartridges/undertow-3.crank") ||
                   !strncmp(file,"Cartridges/probe",16) || !strcmp(file,"Cartridges/sungrid-1.crank") ||
                   !strcmp(file,"Cartridges/relay-4.crank") ||
                   !strcmp(file,"Cartridges/skywire-2.crank") ||
                   !strcmp(file,"Cartridges/sungrid-2.crank") ||
                   !strcmp(file,"Cartridges/ricochet-2.crank") ||
                   (relay_stage && !strncmp(file,"Cartridges/relay-",17)) ||
                   !strcmp(file,"Cartridges/skywire-1.crank") ||
                   !strcmp(file,"Cartridges/ricochet-1.crank"));
            // Simulate a USB change after discovery, before confirmation.
            int replaced=manage_case && !strcmp(manage_case,"changed") && opened==3;
            usb=fopen(replaced ? "replacement" : file,"rb");
        } else if (axis_path) {
            assert(!strncmp(file,"Cartridges/",11) && !strcmp(file+11,axis_name));
            usb=fopen(axis_path,"rb");
        } else if (mounted==TEMPO_ONLY) {
            assert(!strcmp(file,"Cartridges/tempo-1.crank"));
            usb=fopen("build/tempo-1.crank","rb");
        } else if (showcase) {
            assert(!strcmp(file,"Cartridges/ricochet-2.crank") || !strcmp(file,"Cartridges/skywire-2.crank"));
            usb=fopen(file[11]=='s' ? "build/skywire-2.crank" : "build/ricochet-2.crank","rb");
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
    abort();
}

static int close_file(SDFile *file) {
    assert(file==usb && !fclose(usb));
    usb=NULL;
    handles--;
    return 0;
}

static void install(PDCallbackFunction *fn, void *ud) { assert(!ud); callback = fn; }
static void refresh(float rate) { assert(rate == 50); }
static uint8_t *get_frame(void) { return pixels; }
static void mark(int a, int b) { assert(a == 0 && b == HEIGHT - 1); }
static void fail(const char *fmt, ...) { fprintf(stderr, "%s\n", fmt); exit(1); }
static int format(char **out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vasprintf(out, fmt, ap);
    va_end(ap);
    return n;
}
static void logline(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt,ap);
    va_end(ap);
    putchar('\n');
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
