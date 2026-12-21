// Linux smoke test for the packaged simulator module. No timing claims.
#define _GNU_SOURCE
#include "pd_api.h"
#include "run.h"
#include "ink.h"
#include "starter.h"
#include "pursuit.h"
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
static int offline,revision,usage_scans;
static const char *usage_line,*catalog_case;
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
            assert(!strcmp(file,"Cartridges/sungrid-1.crank") ||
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

static void direct_controls(void) {
    uint8_t before[PIXELS_BYTES];
    memcpy(before,pixels,sizeof before);
    int prior=notes;
    tap(kButtonB);
    expect_prompt(-1,78,"PAUSED",2);
    expect_prompt(-1,154,"B   RESUME",1);
    uint8_t frozen[PIXELS_BYTES];
    memcpy(frozen,pixels,sizeof frozen);
    now+=5000;
    tap(kButtonA);
    assert(!memcmp(frozen,pixels,sizeof frozen));
    tap(kButtonB);
    assert(!memcmp(before,pixels,sizeof before) && notes==prior);
    docked=1;
    tap(0);
    expect_prompt(-1,78,"UNDOCK TO PLAY",2);
    docked=0;
    tap(0);
    assert(!memcmp(before,pixels,sizeof before));
    degrees=0; // Fly above the gates without shields until all hull points are gone.
    for (int i=0;i<600;i++) tap(0);
    expect_prompt(-1,78,"SIGNAL LOST",3);
    expect_prompt(-1,159,"A   RETRY     B   HELP",1);
    memcpy(before,pixels,sizeof before);
    tap(kButtonB);
    expect_prompt(-1,78,"CONTROLS",2);
    tap(kButtonB);
    assert(!memcmp(before,pixels,sizeof before));
    tap(kButtonA);
    expect_prompt(348,229,"B PAUSE",1);
    prior=notes;
    tap(kButtonA);
    assert(notes==prior+1 && last_note.hz==110);
    puts("Direct pause, undock, loss, help and retry passed");
}

// Compare the checked cartridge in the hub with the opt-in direct-launch fixture.
static int skywire_replay(PlaydateAPI api,const char *hub,const char *module) {
    enum { STEPS=600, RESULTS=STEPS+600, RETRY=RESULTS+1, FIRST=RETRY+102,
           VICTORY=RETRY+1916, LAST=VICTORY+1 };
    // Fixed crossing ticks and crank targets for seed 25020. Gate one uses
    // the existing shield input. Aim at each subsequent center without feedback.
    static const struct { int tick, angle; } route[]={
        {102,90}, {239,44}, {376,122}, {513,135}, {650,67}, {787,112},
        {898,93}, {1001,139}, {1104,81}, {1207,42}, {1310,62}, {1413,87},
        {1501,105}, {1584,86}, {1667,69}, {1750,85}, {1833,105}, {1916,129}
    };
    uint8_t (*frames)[PIXELS_BYTES]=calloc(STEPS+1,sizeof *frames);
    assert(frames);
    Note expected[STEPS+1]={0};
    static const char *fields[]={"tick","y","hull","score","gates","streak","x","gap",
                                 "half","speed","trail","boost","recharge","flash"};
    enum { FIELDS=sizeof fields/sizeof fields[0] };
    enum { TICK, Y_POS, HULL, SCORE, GATES, STREAK, X_POS, GAP, HALF, SPEED, TRAIL,
           BOOST, RECHARGE, FLASH, FIELD_COUNT };
    _Static_assert((int)FIELD_COUNT==(int)FIELDS,"Skywire field count");
    long long states[LAST+1][FIELDS];
    int matched_notes=0;
    for (int direct=0;direct<2;direct++) {
        if (direct) api.file=NULL;
        void *lib=dlopen(direct?module:(hub?hub:"device/CrankHub.pdx/pdex.so"),RTLD_NOW|RTLD_LOCAL);
        if (!lib) {
            fprintf(stderr,"%s\n",dlerror());
            free(frames);
            return 1;
        }
        int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
        assert(event);
        int (*read_value)(const char *,long long *)=hub ? dlsym(lib,"game_value") : NULL;
        assert(!hub || read_value);
        callback=NULL;
        mounted=!direct;
        degrees=90;
        memset(pixels,0,sizeof pixels);
        event(&api,kEventInit,0);
        assert(callback);
        if (!direct) tap(kButtonLeft);
        notes=0; // Exclude the library navigation sound.
        int recorded=0;
        now=980; // milliseconds() adds 20 before the launch callback seeds Skywire.
        tap(direct?0:kButtonA);
        if (!direct) assert(opened==3 && !handles && live);
        int changes=0;
        int launch_opens=opened, target=0;
        for (int i=0;i<=(hub ? LAST : STEPS);i++) {
            if (i>STEPS) {
                // Miss every remaining gate, then steer and shield on the new run.
                if (i<=RETRY) degrees=0;
                else if (i<=FIRST) degrees=90;
                else if (i<=VICTORY) {
                    if (i-RETRY>route[target].tick) target++;
                    assert(target<18);
                    if (degrees<route[target].angle) degrees++;
                    else if (degrees>route[target].angle) degrees--;
                }
                int prior=notes;
                tap(i==RETRY || i==RETRY+90 ? kButtonA : 0);
                if (i==VICTORY-1) expect_prompt(348,229,direct?"B PAUSE":"B HUB",1);
                if (i==VICTORY) assert(notes==prior+1 && last_note.hz==1047);
                if (i>=VICTORY) {
                    expect_prompt(-1,78,"ALL CLEAR",3);
                    expect_prompt(201,111,"002710",2);
                }
                if (i==RESULTS || i>=VICTORY) {
                    if (i==RESULTS) expect_prompt(-1,78,"SIGNAL LOST",3);
                    expect_prompt(-1,159,direct?"A   RETRY     B   HELP":"A   RETRY     B   HUB",1);
                }
                if (i==RETRY) {
                    assert(now==25020 && opened==launch_opens && !handles);
                    expect_prompt(348,229,direct?"B PAUSE":"B HUB",1);
                }
            } else if (i) {
                degrees=(i*3)%360;
                tap(i%130==9?kButtonA:0);
            }
            if (read_value) for (int j=0;j<FIELDS;j++) {
                long long value;
                if (!read_value(fields[j],&value)) {
                    fprintf(stderr,"Missing or non-integral %s at frame %d\n",fields[j],i);
                    free(frames);
                    return 1;
                }
                if (!direct) states[i][j]=value;
                else if (states[i][j]!=value) {
                    fprintf(stderr,"%s at frame %d: hub %lld, direct %lld\n",
                            fields[j],i,states[i][j],value);
                    free(frames);
                    return 1;
                }
            }
            // Host-specific result screens use different labels. Keep the original
            // image and note trace separate from the extended Lua comparison.
            if (i>STEPS) continue;
            // session_frame emits at most one cue per callback.
            assert(notes==recorded || notes==recorded+1);
            Note actual=notes==recorded ? (Note){0} : last_note;
            recorded=notes;
            if (!direct) expected[i]=actual;
            else if (actual.hz!=expected[i].hz || actual.volume!=expected[i].volume ||
                     actual.length!=expected[i].length) {
                fprintf(stderr,"Audio mismatch at frame %d (expected %.0f Hz, got %.0f Hz)\n",
                        i,expected[i].hz,actual.hz);
                free(frames);
                return 1;
            }
            // Verify each host label, then compare the entire expected image.
            if (!direct) {
                // Later mountain tips can touch the first row of the hub label.
                if (!i) expect_prompt(348,229,"B HUB",1);
                canvas(frames[i],0);
                memcpy(frames[i],pixels,sizeof pixels);
                box(344,229,48,7,0);
                text(348,229,"B PAUSE",1,1);
            } else if (memcmp(frames[i],pixels,sizeof pixels)) {
                fprintf(stderr,"Mismatch frame %d\n",i);
                free(frames);
                return 1;
            }
            if (i && memcmp(frames[i-1],direct ? pixels : frames[i],sizeof pixels)) changes++;
        }
        assert(changes==STEPS && notes>0 && live);
        matched_notes=recorded;
        if (direct) {
            if (hub) tap(kButtonA); // Leave victory before exercising pause.
            direct_controls();
        }
        else {
            tap(kButtonB);
            assert(!live && !disabled);
        }
        event(&api,kEventTerminate,0);
        assert(!live && !handles && !disabled);
        dlclose(lib);
        printf("%s: %d changed frames\n",direct?"Direct":"Hub",changes);
    }
    free(frames);
    if (hub) {
        // A at frame 9 activates the shield. Verify both timers and first gate.
        assert(states[8][BOOST]==0 && states[9][BOOST]==36 && states[10][BOOST]==35);
        assert(states[8][RECHARGE]==0 && states[9][RECHARGE]==210 && states[10][RECHARGE]==209);
        assert(states[101][GATES]==0 && states[102][GATES]==1);
        const long long *lost=states[RESULTS], *fresh=states[RETRY];
        assert(states[STEPS][HULL]>0 && lost[HULL]==0 && lost[SCORE]>0 && lost[GATES]>0);
        // The final score and entire game state stay frozen until A.
        assert(lost[TICK]==787 && states[786][HULL]==1);
        for (int i=(int)lost[TICK];i<RESULTS;i++)
            assert(!memcmp(states[i],lost,sizeof states[0]));
        // The same cartridge restarts with the retry clock as its new seed.
        for (int j=0;j<FIELDS;j++) if (j!=GAP) assert(fresh[j]==states[0][j]);
        assert(fresh[HULL]==3 && fresh[TICK]==0 && fresh[SCORE]==0 && fresh[GATES]==0);
        assert(fresh[GAP]==73 && states[0][GAP]==108);
        assert(states[RETRY+1][Y_POS]==120 && states[RETRY+90][BOOST]==36);
        assert(states[FIRST][TICK]==102 && states[FIRST][GATES]==1);
        assert(states[FIRST][HULL]==3 && states[FIRST][SCORE]==20);
        for (int gate=0;gate<18;gate++) {
            int frame=RETRY+route[gate].tick;
            assert(states[frame-1][GATES]==gate && states[frame][GATES]==gate+1);
            assert(states[frame][HULL]==3);
        }
        // Streak awards 20..120 then caps at 120. All but gate one earn 50 extra.
        assert(states[VICTORY][TICK]==1916 && states[VICTORY][SCORE]==2710);
        assert(!memcmp(states[VICTORY],states[LAST],sizeof states[0]));
        printf("%d matching snapshots of %d Lua fields, loss at tick %lld, retry won 18/18 with 2710 points\n",
               LAST+1,FIELDS,lost[TICK]);
    }
    printf("%d matching frames with verified prompts, %d matching playNote calls\n",STEPS+1,matched_notes);
    return 0;
}

// Check the full top edge of the paddle, excluding the two side walls.
static void paddle_step(int angle_deg,PDButtons buttons_down,int center) {
    degrees=angle_deg;
    PDButtons pushed=buttons_down & ~held;
    held=buttons_down;
    tap(pushed);
    for (int x=4;x<396;x++) {
        int lit=!!(pixels[211*STRIDE+x/8] & (128>>(x%8)));
        if (lit!=(x>=center-33 && x<center+33)) {
            fprintf(stderr,"Paddle mismatch at x=%d, expected center %d (angle %d, held %d)\n",
                    x,center,angle_deg,(int)held);
            exit(1);
        }
    }
}

typedef int (*ReadField)(const char *,long long *);

static void check_field(ReadField read,int tick,const char *name,int expected) {
    long long value;
    if (!read(name,&value)) {
        fprintf(stderr,"Ricochet tick %d: missing or non-integral %s\n",tick,name);
        exit(1);
    }
    if (value!=expected) {
        fprintf(stderr,"Ricochet tick %d: %s=%lld, expected %d\n",tick,name,value,expected);
        exit(1);
    }
}

// Repeat the budget trace from the serve (tick 1), or leave the paddle centered.
static void ricochet_return(ReadField read,int catch_ball) {
    check_field(read,36,"y",94);
    check_field(read,36,"vy",3);
    check_field(read,36,"left",23);
    check_field(read,36,"lives",3);
    for (int tick=37;tick<=(catch_ball ? 74 : 85);tick++) {
        held=catch_ball && tick<=65 ? kButtonRight : 0;
        tap(held && tick==37 ? kButtonRight : 0);
        check_field(read,tick,"score",100);
        check_field(read,tick,"lives",tick>=84 ? 2 : 3);
        if (tick==72 || tick==73) {
            check_field(read,tick,"x",200+2*tick);
            check_field(read,tick,"paddle",catch_ball ? 345 : 200);
        }
        if (tick==85) {
            check_field(read,tick,"y",202);
            expect_prompt(148,130,"A LAUNCH",2);
        } else if (catch_ball && tick>=73) {
            check_field(read,tick,"vy",-3);
            check_field(read,tick,"y",tick==73 ? 204 : 201);
        } else {
            check_field(read,tick,"vy",3);
            check_field(read,tick,"y",94+3*(tick-36));
        }
    }
    expect_prompt(319,2,"000100",2);
}

static int starter_steps(void) {
    for (int step=0;step<4;step++) {
        tap(starter_pressed(step) ? kButtonA : 0);
        if (!starter_pixels(pixels,step)) return 0;
    }
    puts("Starter direct: left, A moves right, release holds, A moves left");
    return 1;
}

static int bearing_steps(void) {
    degrees=0;
    tap(kButtonA);
    expect_prompt(330,12,"0000",2);
    assert(notes==0);
    tap(0);
    degrees=90;
    tap(kButtonA);
    expect_prompt(330,12,"0001",2);
    assert(notes==1 && last_note.hz==587);
    tap(kButtonB);
    expect_prompt(-1,126,"A TO LOCK",1);
    puts("Bearing replay: miss, lock, score, cue and manifest help passed");
    return 1;
}

static int relay_steps(void) {
    degrees=0;
    tap(0);
    tap(kButtonA);
    expect_prompt(334,12,"000",3);
    assert(last_note.hz==110);
    degrees=90;
    for (int i=0;i<18;i++) tap(0);
    tap(kButtonA); // One tick too early.
    expect_prompt(308,158,"HOLD",2);
    expect_prompt(12,215,"TOO SOON   WAIT FOR FULL BARS",2);
    expect_prompt(334,12,"000",3);
    if (!axis_path) {
        tap(kButtonB);
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(308,158,"HOLD",2);
    }
    tap(0);
    expect_prompt(12,215,"FULL BARS   TAP A AGAIN",2);
    expect_prompt(334,12,"000",3);
    degrees=110;
    tap(0);
    expect_prompt(308,158,"TUNE",2);
    expect_prompt(12,215,"CRANK TO ARC   HOLD   A TO LOCK",1);

    const int bearings[]={90,225,356,90}; // Cross north, then replay the first lock.
    const char *scores[]={"100","200","300","100"};
    for (int i=0;i<4;i++) {
        degrees=bearings[i];
        for (int tick=0;tick<19;tick++) tap(0);
        expect_prompt(308,158,"HOLD",2);
        tap(0);
        expect_prompt(308,158,"A LOCK",2);
        tap(kButtonA);
        expect_prompt(334,12,scores[i],3);
        assert(last_note.hz==(i==2 ? 1047 : 587));
        if (i==2) {
            expect_prompt(-1,78,"ALL CLEAR",3);
            expect_prompt(201,111,"000300",2);
            expect_prompt(-1,159,axis_path ? "A   RETRY     B   HUB" : "A   RETRY     B   HELP",1);
            tap(0);
            tap(kButtonA);
            expect_prompt(334,12,"000",3);
            expect_prompt(308,158,"TUNE",2);
        }
    }
    printf("%s Relay: early press, reset, three locks, 300 points, retry and first lock passed\n",
           axis_path ? "Hub" : "Direct");
    return 1;
}

static int sungrid_steps(void) {
    // At 90 degrees the cursor starts on the center lamp. Holding Left
    // must move once. Three identical edge pulses exhaust the first grid.
    tap(0);
    expect_prompt(14,14,"SUNGRID",3);
    held=kButtonLeft;
    tap(kButtonLeft);
    for (int t=0;t<10;t++) tap(0);
    held=0;
    tap(0);
    for (int i=0;i<3;i++) {
        tap(kButtonA);
        tap(0);
    }
    expect_prompt(81,218,"OUT OF PULSES   TRY THIS GRID AGAIN",1);
    // Zero-based row-major solutions. Cross north in both directions.
    const int route[][5]={{4},{0,8},{1,3,8},{0,2,4,7},{1,2,3,6,8}};
    for (int round=0;round<2;round++) {
        for (int level=0;level<5;level++) {
            char grid[]={ '1'+level,0 };
            expect_prompt(28,145,grid,3);
            int cell=4;
            for (int i=0;i<=level;i++) {
                int next=route[level][i];
                int steps=(next-cell+13)%9-4;
                degrees=((int)degrees+steps*40+360)%360;
                tap(0);
                tap(kButtonA);
                tap(0);
                cell=next;
            }
        }
        expect_prompt(-1,78,"ALL CLEAR",3);
        expect_prompt(201,111,round ? "000500" : "000460",2);
        tap(kButtonA);
        tap(0);
        expect_prompt(333,14,"000",3);
    }
    // Clear the first two grids using only discrete D-pad edges.
    tap(kButtonA);
    tap(0);
    const PDButtons moves[]={kButtonUp,kButtonLeft,kButtonA,kButtonUp,kButtonLeft,kButtonA};
    for (int i=0;i<6;i++) {
        held=moves[i];
        tap(held);
        held=0;
        tap(0);
    }
    expect_prompt(28,145,"3",3);
    expect_prompt(333,14,"200",3);
    if (axis_path || offline) {
        tap(kButtonB);
        assert(!live && !handles);
        tap(kButtonA);
        expect_prompt(28,145,"1",3);
    }
    printf("%s Sungrid: exhaustion, five grids, 460 and 500, retry and D-pad passed\n",
           offline ? "Offline Hub" : axis_path ? "Hub" : "Direct");
    return 1;
}

static int vertical_steps(void) {
    // The Lua probe draws dy + 1. Repeat held Up with no new press edge.
    const PDButtons buttons[]={kButtonUp,kButtonUp,kButtonDown,0,kButtonUp|kButtonDown};
    const char *digits[]={"0","0","2","1","1"};
    for (int i=0;i<5;i++) {
        PDButtons pushed=buttons[i] & ~held;
        held=buttons[i];
        tap(pushed);
        expect_prompt(20,20,digits[i],2);
    }
    held=0;
    tap(kButtonB);
    if (axis_path) {
        assert(!live && !handles);
        tap(kButtonA); // Reopen the selected cartridge from the library.
        assert(live);
        expect_prompt(20,20,"1",2);
    } else {
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(348,229,"B PAUSE",1);
        held=kButtonDown;
        tap(kButtonDown);
        expect_prompt(20,20,"2",2);
        held=0;
    }
    printf("%s: Up, held Up, Down, release, opposite directions and B passed\n",
           axis_path ? "Hub" : "Direct");
    return 1;
}

static char **preview_steps;

static int preview(void) {
    const char *host=axis_path ? "hub" : "direct";
    int tick=0;
    const PDButtons buttons[]={kButtonUp,kButtonDown,kButtonLeft,kButtonRight,kButtonA,kButtonB};
    const char *keys="UDLRAB";
    if (!live) return 0;
    for (int i=0;preview_steps[i];i++) {
        int count,angle;
        char input[6];
        if (sscanf(preview_steps[i],"%3d:%3d:%5s",&count,&angle,input)!=3 ||
            count<1 || count>150 || angle<0 || angle>359) return 0;
        PDButtons previous=held;
        held=0;
        for (int k=0;keys[k];k++) if (strchr(input,keys[k])) held|=buttons[k];
        degrees=angle;
        int before=notes;
        for (int j=0;j<count;j++) {
            tap(j ? 0 : held & ~previous);
            if (!live && !(axis_path && held==kButtonB)) return 0;
        }
        tick+=count;
        char name[64];
        snprintf(name,sizeof name,"%s-%04d.pbm",host,tick);
        FILE *image=fopen(name,"wb");
        if (!image) return 0;
        fprintf(image,"P4\n400 240\n");
        for (int y=0;y<HEIGHT;y++)
            for (int x=0;x<WIDTH/8;x++) fputc(~pixels[y*STRIDE+x]&255,image);
        int error=ferror(image);
        if (fclose(image) || error) return 0;
        printf("%s %s notes=%d last_hz=%.0f%s\n",name,preview_steps[i],notes-before,
               notes==before ? 0 : last_note.hz,held==kButtonB ? " navigation" : "");
    }
    return 1;
}

static int local_replay(PlaydateAPI api,const char *module,int (*steps)(void)) {
    mounted=axis_path!=NULL;
    if (!mounted) api.file=NULL;
    callback=NULL;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) { fprintf(stderr,"%s\n",dlerror()); return 1; }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    assert(callback);
    now=mounted && steps==preview ? 960 : 980; // Preview launches both hosts at 1000 ms.
    if (mounted) tap(kButtonLeft);
    tap(mounted ? kButtonA : 0);
    int ok=steps();
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    return !ok;
}

static int ricochet_start(PlaydateAPI api,const char *module,int direct,int replay) {
    mounted=direct ? 0 : RICOCHET_ONLY;
    if (direct) api.file=NULL;
    callback=NULL;
    degrees=350;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr,"%s\n",dlerror());
        return 1;
    }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    assert(callback);
    if (!direct) tap(kButtonLeft);
    notes=0;
    now=980;
    tap(direct ? 0 : kButtonA);
    assert(live);
    expect_prompt(10,6,"RICOCHET",1);
    expect_prompt(148,130,"A LAUNCH",2);
    expect_prompt(319,2,"000000",2);
    if (direct) expect_prompt(348,229,"B PAUSE",1);
    else expect_prompt(139,230,"B   BACK TO CRANKHUB",1);

    // Each 20 degree step moves 27 pixels, including both zero crossings.
    paddle_step(350,0,200);
    paddle_step(10,0,227);
    paddle_step(350,0,200);
    for (int i=1;i<=7;i++) paddle_step((350+20*i)%360,0,i<6 ? 200+27*i : 360);
    // Hold beyond the left limit, then return to the original serve position.
    for (int i=1;i<=65;i++) paddle_step(130,kButtonLeft,i<64 ? 360-5*i : 40);
    for (int i=1;i<=32;i++) paddle_step(130,kButtonRight,40+5*i);
    paddle_step(130,0,200);
    tap(kButtonA);
    assert(notes==1 && last_note.hz==784);
    for (int i=0;i<35;i++) tap(0);
    expect_prompt(319,2,"000100",2);
    assert(notes==2 && last_note.hz==587);
    if (memory_log) {
        assert(memory_step==3);
        tap(kButtonB);
        assert(memory_step==5 && !live);
    }
    if (replay) {
        ReadField read=dlsym(lib,"game_value");
        assert(read);
        ricochet_return(read,replay>0);
        printf("Ricochet %s: %s, 100 points\n",direct ? "direct" : "hub",
               replay>0 ? "bounce at tick 73, 3 lives" : "miss at tick 84, 2 lives");
    }
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    printf("Ricochet %s: paddle wrap, both limits, launch and first brick (100 points) passed\n",
           direct ? "direct" : "hub");
    return 0;
}

// Start at the first frame of star two after the boosted catch. The HUD
// and note stream independently locate each catch and the next spawn.
static void tempo_ramp(void) {
    static const int targets[]={305,8,226,69};
    static const char *scores[]={"000010","000060","000120","000190","000270"};
    static const char *stars[]={"02","03","04","05","06"};
    for (int i=0;i<4;i++) {
        int flight=i==3 ? 51 : 58;
        int prior=notes;
        for (int tick=1;tick<flight;tick++) {
            // Move at most four degrees per tick along the shorter arc.
            int delta=(targets[i]-(int)degrees+540)%360-180;
            int step=delta>4 ? 4 : delta< -4 ? -4 : delta;
            degrees=((int)degrees+step+360)%360;
            tap(0);
            assert(notes==prior);
        }
        expect_prompt(318,26,scores[i],2);
        tap(0);
        assert(notes==prior+1 && last_note.hz==587);
        expect_prompt(318,26,scores[i+1],2);
        for (int tick=0;tick<10;tick++) tap(0);
        expect_prompt(318,98,stars[i],2);
        tap(0);
        expect_prompt(318,98,stars[i+1],2);
    }
}

static int tempo_start(PlaydateAPI api,const char *module,int direct) {
    mounted=direct ? 0 : TEMPO_ONLY;
    if (direct) api.file=NULL;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr,"%s\n",dlerror());
        return 1;
    }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    for (int boost=0;boost<=1;boost++) {
        callback=NULL;
        // Seed 1000 puts the first star at 61 degrees. A 40-degree offset
        // misses the normal 24-degree arc but fits inside the boosted 64.
        degrees=101;
        event(&api,kEventInit,0);
        assert(callback);
        if (!direct) tap(kButtonLeft);
        notes=0;
        now=980;
        tap(direct ? 0 : kButtonA);
        assert(live);
        expect_prompt(10,36,"RUSH",3);
        expect_prompt(318,98,"01",2);
        if (direct) expect_prompt(348,220,"B PAUSE",1);
        else expect_prompt(318,220,"B  HUB",1);
        for (int tick=1;tick<=57;tick++) tap(boost && tick==20 ? kButtonA : 0);
        assert(notes==boost && (!boost || last_note.hz==110));
        expect_prompt(318,26,"000000",2);
        tap(0);
        expect_prompt(318,26,boost ? "000010" : "000000",2);
        expect_prompt(11,160,boost ? "01" : "00",2);
        assert(notes==boost+1 && last_note.hz==(boost ? 587 : 82));
        for (int i=0;i<11;i++) tap(0);
        expect_prompt(318,98,"02",2);
        if (boost) tempo_ramp();
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
    }
    dlclose(lib);
    printf("Tempo %s: miss, boost, 58 to 51 ticks at star 5, 270 points passed\n",
           direct ? "direct" : "hub");
    return 0;
}

static enum accessReply offline_request(const char *host,int port,bool tls,const char *why,
                                        AccessRequestCallback *cb,void *context) {
    (void)host; (void)port; (void)tls; (void)why; (void)cb; (void)context;
    fail("Unexpected offline network permission request");
    return kAccessDeny;
}

static HTTPConnection *offline_connect(const char *host,int port,bool tls) {
    (void)host; (void)port; (void)tls;
    fail("Unexpected offline connection");
    return NULL;
}

static void expect_wave(int wave) {
    // Blacktide renders its wave number in black on the white HUD.
    uint8_t expected[PIXELS_BYTES];
    canvas(expected,1);
    number(193,6,wave,1,1,0);
    // All five glyph columns fit in byte 24, bits 6 through 2.
    for (int y=6;y<13;y++)
        assert(!((pixels[y*STRIDE+24]^expected[y*STRIDE+24]) & 0x7c));
}

static int blacktide_replay(PlaydateAPI api,const char *direct) {
    const PDButtons square[]={kButtonRight,kButtonUp,kButtonLeft,kButtonDown};
    enum { PICK=WAVE_TICKS+10, END=PICK+11 };
    FILE *frames=tmpfile();
    assert(frames);
    for (int pass=0;pass<2;pass++) {
        if (pass) api.file=NULL;
        void *lib=dlopen(pass ? direct : "device/CrankHub.pdx/pdex.so",RTLD_NOW|RTLD_LOCAL);
        if (!lib) { fprintf(stderr,"%s\n",dlerror()); return 1; }
        int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
        assert(event);
        now=980;
        callback=NULL;
        notes=0;
        event(&api,kEventInit,0);
        assert(callback);
        for (int i=0;i<=END;i++) {
            degrees=(i*3)%360;
            PDButtons previous=held;
            held=i && i<=WAVE_TICKS ? square[((i-1)/40)%4] : 0;
            if (i==PICK) held=kButtonRight; // Rapid fire after the 200 ms guard.
            tap(!i && !pass ? kButtonA : held & ~previous);
            assert(live);
            if (i==0) expect_wave(1);
            if (i>=WAVE_TICKS && i<PICK) expect_prompt(-1,79,"PICK A REFIT",3);
            if (i==PICK) {
                expect_wave(2);
                assert(last_note.hz==784);
                notes=0;
            }
            // The first three shots move from ticks 1/7/13 to 1/6/11.
            if ((i>=1 && i<=13) || i>PICK) {
                int tick=i>PICK ? i-PICK : i;
                assert(notes==1+(tick-1)/(i>PICK ? 5 : 6) && last_note.hz==174);
            }
            if (!pass) {
                assert(fwrite(pixels,1,sizeof pixels,frames)==sizeof pixels);
            } else {
                uint8_t expected[PIXELS_BYTES];
                assert(fread(expected,1,sizeof expected,frames)==sizeof expected);
                if (memcmp(expected,pixels,sizeof pixels)) {
                    fprintf(stderr,"Blacktide frame %d differs\n",i);
                    return 1;
                }
            }
        }
        held=0;
        docked=1;
        tap(0);
        expect_prompt(-1,86,"PAUSED",4);
        docked=0;
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        rewind(frames);
    }
    fclose(frames);
    printf("Blacktide: %d identical frames, wave 2 rapid fire (6 to 5 ticks) and dock pause passed\n",END+1);
    return 0;
}

static int save_reads,renames;
static int fault(const char *name) {
    return recovery && !strcmp(recovery,name);
}

static int offline_rename(const char *from,const char *to) {
    renames++;
    if ((fault("reset-fail") && !strstr(to,".bak")) || (fault("exit-retry") && renames==1)) return -1;
    return pd_rename(from,to);
}

static SDFile *offline_open(const char *name,FileOptions mode) {
    if (!strncmp(name,"Saves/",6)) assert(access("Evidence",F_OK)==0);
    if (catalog_case && (!strcmp(name,"Cartridges/.crankhub.part") || !strcmp(name,"Evidence/.index.part")))
        return fopen(name,mode==kFileWrite ? "wbx" : "rb");
    if (!strncmp(name,"Cartridges/",11)) return open_file(name,mode);
    if (mode==kFileReadData && strstr(name,".sav") && !strstr(name,".bak")) {
        save_reads++;
        if (fault("read-error") || (fault("late-read") && save_reads==3)) return NULL;
    }
    if (fault("backup-read") && strstr(name,".bak")) return NULL;
    return pd_open(name,mode);
}
static int offline_read(SDFile *f,void *bytes,unsigned n) {
    if (f==usb) return read_game(f,bytes,n);
    int count=pd_read(f,bytes,n);
    // One successful-looking read returns a bad CRC from a healthy file.
    if (fault("unstable") && save_reads==1 && count>0 && ftell(f)==160)
        ((uint8_t *)bytes)[count-1]^=1;
    return count;
}
static int offline_close(SDFile *f) {
    return f==usb ? close_file(f) : pd_close(f);
}
static int offline_list(const char *path,void (*visit)(const char *,void *),void *ud,int hidden) {
    if (!strcmp(path,"Saves")) return pd_list(path,visit,ud,hidden);
    if (!hidden) return list_games(path,visit,ud,hidden);
    if (!strcmp(path,"Cartridges")) usage_scans++;
    DIR *dir=opendir(path);
    if (!dir) return -1;
    struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (strcmp(entry->d_name,".") && strcmp(entry->d_name,"..")) visit(entry->d_name,ud);
    }
    return closedir(dir);
}

// In disposable libraries keep the removed bytes available for comparison.
static int removals;
static int offline_unlink(const char *path,int recursive) {
    assert(manage_case && !recursive && !handles && !removals);
    assert(!strcmp(path,relay_stage ? "Cartridges/relay-3.crank" :
                        revision==1 ? "Cartridges/ricochet-1.crank" : "Cartridges/skywire-1.crank"));
    removals++;
    if (!strcmp(manage_case,"denied")) return -1;
    assert(access("held-package",F_OK)!=0);
    return rename(path,"held-package");
}

static void manage_replay(int count) {
    const char *title=relay_stage ? "RELAY" : count==1 ? "RICOCHET" : "SKYWIRE";
    if (count==6) for (int i=0;i<3;i++) tap(kButtonLeft);
    tap(kButtonDown);
    expect_prompt(-1,12,"REMOVE CARTRIDGE",2);
    expect_prompt(158,51,title,3);
    expect_prompt(181,82,title,1);
    expect_prompt(215,99,relay_stage ? "0003" : "0001",1);
    expect_prompt(-1,127,"SAVES AND BACKUPS STAY",2);
    tap(kButtonA); // Default KEEP
    expect_prompt(241,12,"DOWN INFO",1);
    tap(kButtonDown);
    tap(kButtonRight);
    tap(kButtonB);
    expect_prompt(241,12,"DOWN INFO",1);
    assert(!removals && opened==count);
    if (!strcmp(manage_case,"cancel")) return;
    tap(kButtonDown);
    tap(kButtonRight);
    broken=!strcmp(manage_case,"unreadable") ? 2 : 0;
    tap(kButtonA);
    int rejected=broken || !strcmp(manage_case,"changed");
    assert(removals==!rejected);
    if (rejected || !strcmp(manage_case,"denied")) {
        expect_prompt(142,110,"REMOVAL FAILED",2);
        tap(kButtonB);
        expect_prompt(241,12,"DOWN INFO",1);
        return;
    }
    assert(opened==2*count); // Recheck followed by discovery of count - 1 files.
    if (count==1) {
        expect_prompt(241,12,"LIBRARY",1);
        return;
    }
    tap(kButtonDown);
    expect_prompt(158,51,relay_stage ? "RELAY" : "RICOCHET",3);
    expect_prompt(215,99,count==6 ? "0004" : relay_stage ? "0002" : "0001",1);
    tap(kButtonB);
    if (!relay_stage) {
        tap(kButtonA);
        assert(live);
        expect_prompt(148,130,"A LAUNCH",2);
        docked=1;
        tap(0);
        expect_prompt(198,133,"000100",1);
        tap(kButtonB);
    }
}

static int offline_replay(PlaydateAPI api,const char *module,int records) {
    struct playdate_http http={.requestAccess=offline_request,.newConnection=offline_connect};
    struct playdate_network network={.http=catalog_case ? &catalog_http : &http};
    api.network=&network;
    struct playdate_file disk=mock;
    disk.open=offline_open;
    if (manage_case) disk.unlink=offline_unlink;
    disk.rename=offline_rename;
    disk.read=offline_read;
    disk.close=offline_close;
    disk.listfiles=offline_list;
    api.file=&disk;
    offline=mounted=1;
    now=0;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    assert(lib);
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    if (sungrid_offline) {
        assert(opened==1);
        tap(kButtonLeft);
        tap(kButtonA);
        assert(live && sungrid_steps());
        event(&api,kEventTerminate,0);
        assert(!live && !handles && !opens);
        dlclose(lib);
        return 0;
    }
    if (usage_line || catalog_case) {
        if (usage_line) {
            for (int i=1;i<=2;i++) {
                tap(kButtonB);
                for (int j=0;j<10;j++) tap(0);
                expect_prompt(-1,195,usage_line,1);
                assert(usage_scans==i && !opens);
                tap(kButtonB);
            }
        } else {
            tap(kButtonUp);
            assert(!opens);
            tap(kButtonA);
            for (int i=0;i<20;i++) tap(0);
            assert(opens==1 && !active);
            if (!strcmp(catalog_case,"modified")) {
                expect_prompt(-1,84,"CATALOG NOT VERIFIED",2);
                tap(kButtonB);
                assert(opens==1 && !active);
            } else if (!strcmp(catalog_case,"public")) {
                int sun=!strcmp(game,"sungrid-1.crank");
                tap(kButtonDown); // Skywire -> Ricochet
                if (sun) tap(kButtonDown);
                tap(kButtonA);
                for (int i=0;i<50;i++) tap(0);
                assert(opens==2 && !active && opened==1);
                tap(kButtonA);
                assert(live);
                if (sun) expect_prompt(14,14,"SUNGRID",3);
                else expect_prompt(148,130,"A LAUNCH",2);
                tap(kButtonB);
            }
            int retry=!strcmp(catalog_case,"retry");
            int update=!strcmp(catalog_case,"update");
            if (!strcmp(catalog_case,"cancel") || !strcmp(catalog_case,"exit") ||
                !strcmp(catalog_case,"back") || retry) {
                expect_prompt(-1,201,"LOCAL R0001   KEEPS OLD VERSION / USES ONE SLOT",1);
                mode=PARTIAL;
                tap(kButtonA);
                tap(0);
                tap(0);
                assert(active && opens==2 && cursor>0 && cursor<size && http_closed);
                if (!strcmp(catalog_case,"exit")) {
                    event(&api,kEventTerminate,0);
                    assert(!active && !live && !handles);
                    dlclose(lib);
                    return 0;
                }
                if (strcmp(catalog_case,"cancel")) {
                    http_closed((HTTPConnection *)&active);
                    for (int i=0;i<60;i++) tap(0);
                    assert(!active && opens==2);
                    expect_prompt(-1,71,"RICOCHET R0002",2);
                    expect_prompt(-1,110,"INCOMPLETE RESPONSE",2);
                    expect_prompt(-1,224,"A  RETRY    B  LIBRARY",1);
                }
                if (retry) {
                    tap(kButtonA);
                    tap(0);
                    assert(active && opens==3 && cursor==0);
                    tap(0);
                    now+=46000;
                    tap(0);
                    expect_prompt(-1,110,"REQUEST TIMED OUT",2);
                    assert(!active && opens==3);
                    mode=NORMAL;
                } else {
                    tap(kButtonB);
                    assert(!active && opens==2);
                    tap(kButtonLeft);
                    tap(kButtonDown);
                    expect_prompt(215,99,"0001",1);
                }
            }
            if (update || retry) {
                if (retry) expect_prompt(-1,153,"RETRY FROM THE START",1);
                else expect_prompt(-1,201,"LOCAL R0001   KEEPS OLD VERSION / USES ONE SLOT",1);
                tap(kButtonA);
                for (int i=0;i<30;i++) tap(0);
                assert(opens==(retry ? 4 : 2) && !active);
                tap(kButtonDown);
                expect_prompt(215,99,"0002",1);
                tap(kButtonB);
                tap(kButtonA);
                expect_prompt(148,130,"A LAUNCH",2);
                docked=1;
                tap(0);
                expect_prompt(198,133,"000100",1);
                tap(kButtonB);
            } else if (!strcmp(catalog_case,"installed")) {
                expect_prompt(-1,201,"LOCAL R0002   IN LIBRARY",1);
                tap(kButtonA);
                tap(0);
                assert(opens==1 && !active);
            } else if (!strcmp(catalog_case,"older")) {
                expect_prompt(-1,201,"LOCAL R0002   OLDER / NEWER SAVES UNAVAILABLE",1);
                tap(kButtonB);
                assert(opens==1);
            }
        }
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        return 0;
    }
    int count=revision ? revision : 2;
    assert(callback && opened==count && !handles && !live);
    tap(kButtonLeft);
    if (manage_case) {
        // Waking the device must disarm a pending removal.
        tap(kButtonDown);
        tap(kButtonRight);
        event(&api,kEventResume,0);
        tap(kButtonA);
        assert(!removals);
        expect_prompt(241,12,"DOWN INFO",1);
        manage_replay(count);
        event(&api,kEventTerminate,0);
        assert(!handles && !live);
        dlclose(lib);
        return 0;
    }
    if (!revision) tap(kButtonLeft); // Ricochet sorts before Skywire.
    tap(kButtonA);
    assert(live && opened==count+1);
    if (recovery && !fault("exit-retry")) {
        if (fault("reset") || fault("empty")) {
            if (fault("reset")) expect_prompt(-1,185,"BACKUP KEPT   NEW SAVE",2);
            docked=1;
            tap(0);
            expect_prompt(198,133,"000000",1);
        } else {
            expect_prompt(105,185,"SAVE UNAVAILABLE",2);
        }
        tap(kButtonB);
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        return 0;
    }
    if (shorten || fail_rename) expect_prompt(105,185,"SAVE UNAVAILABLE",2);
    if (records) {
        docked=1;
        tap(0);
        expect_prompt(198,133,relay_stage && !strcmp(relay_stage,"restored") ? "000200" : "000100",1);
        docked=0;
        tap(0);
    }
    if (relay_stage) {
        int resumed=!strcmp(relay_stage,"wake");
        int retry=resumed || !strcmp(relay_stage,"retry");
        int win=retry || !strcmp(relay_stage,"full") || !strcmp(relay_stage,"win");
        int resume=win || !strcmp(relay_stage,"resume");
        int base=!strcmp(relay_stage,"base") || !strcmp(relay_stage,"restored");
        shorten=!strcmp(relay_stage,"short");
        tap(0);
        if (base) expect_prompt(12,215,"UP TO RESUME AT BASE",1);
        else if (resume) expect_prompt(12,215,"UP TO RESUME AT SHIP",1);
        else expect_prompt(12,215,"CRANK TO ARC   HOLD   A TO LOCK",1);
        held=kButtonUp;
        tap(kButtonUp);
        held=0;
        expect_prompt(334,12,"000",3);
        degrees=base ? 356 : resume ? 225 : 90;
        for (int tick=0;tick<20;tick++) tap(0);
        expect_prompt(308,158,"A LOCK",2);
        tap(kButtonA);
        if (base) expect_prompt(201,111,"000100",2);
        else expect_prompt(334,12,"100",3);
        if (win) {
            degrees=356;
            for (int tick=0;tick<20;tick++) tap(0);
            expect_prompt(308,158,"A LOCK",2);
            assert(!space_errors);
            tap(kButtonA);
            expect_prompt(201,111,"000200",2);
            if (full_at) {
                assert(space_errors==1);
                expect_prompt(105,185,"SAVE UNAVAILABLE",2);
                if (retry) full_at=SPACE_OK;
                if (resumed) {
                    int previous=renames;
                    event(&api,kEventResume,0);
                    assert(renames==previous+1);
                }
            }
        }
        tap(kButtonB);
        if (win) assert(space_errors==(retry ? 1 : full_at ? 2 : 0));
        if (shorten || full_at) expect_prompt(105,185,"SAVE UNAVAILABLE",2);
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        printf("Relay %d %s: locked %s via menu\n",revision,relay_stage,base ? "BASE" : resume ? "SHIP" : "BUOY");
        return 0;
    }
    expect_prompt(148,130,"A LAUNCH",2);
    tap(0);
    tap(kButtonA);
    for (int tick=0;tick<35;tick++) tap(0);
    expect_prompt(319,2,"000100",2);
    tap(kButtonB);
    assert(!live);
    if (revision) {
        event(&api,kEventTerminate,0);
        assert(!handles);
        dlclose(lib);
        if (fault("exit-retry")) assert(renames==2);
        printf("Offline menu: Ricochet %d scored 100, prior BEST checked=%d\n",revision,records);
        return 0;
    }
    tap(kButtonRight);
    degrees=0;
    now=980;
    tap(kButtonA);
    assert(live && opened==4);
    // Shield the first gate from outside its target for exactly 20 points.
    for (int tick=1;tick<=102;tick++) tap(tick==90 ? kButtonA : 0);
    expect_prompt(333,6,"000020",1);
    if (records) {
        docked=1;
        tap(0);
        expect_prompt(198,133,"000020",1);
    }
    tap(kButtonB);
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    puts("Fresh offline hub: Ricochet 100, Skywire 20, no HTTP access");
    return 0;
}

int main(int argc,char **argv) {
    struct playdate_sys sys = {.realloc=realloc, .formatString=format, .error=fail,
        .getReduceFlashing=reduce_flashing, .isCrankDocked=is_docked, .getCrankAngle=angle, .setCrankSoundsDisabled=mute,
        .getButtonState=buttons, .getCurrentTimeMilliseconds=milliseconds,
        .setUpdateCallback=install, .logToConsole=logline,
        .getElapsedTime=timer, .resetElapsedTime=reset_timer};
    struct playdate_display display = {.setRefreshRate=refresh};
    struct playdate_graphics gfx = {.clear=clear, .loadFont=load, .setFont=font,
        .drawText=draw, .getFrame=get_frame, .markUpdatedRows=mark};
    struct playdate_file files = {.open=open_file, .write=write_csv, .close=close_file,
        .read=read_game,.mkdir=folder,.listfiles=list_games};
    struct playdate_sound_synth synth = {.newSynth=make_synth,.freeSynth=free_synth,
        .setWaveform=waveform,.playNote=note};
    struct playdate_sound sound = {.synth=&synth};
    PlaydateAPI api = {.sound=&sound,.system=&sys, .display=&display, .graphics=&gfx, .file=&files};
    if (argc>=5 && argc<=12 && !strcmp(argv[1],"--preview")) {
        if (strcmp(argv[2],"-")) {
            axis_path=argv[2];
            axis_name=strrchr(axis_path,'/');
            axis_name=axis_name ? axis_name+1 : axis_path;
        }
        preview_steps=argv+4;
        return local_replay(api,argv[3],preview);
    }
    if (argc==3 && !strcmp(argv[1],"--blacktide")) return blacktide_replay(api,argv[2]);
    if ((argc==5 || argc==6) && !strcmp(argv[1],"--relay-save")) {
        revision=atoi(argv[3]);
        relay_stage=argv[4];
        if (argc==6) {
            if (!strcmp(argv[5],"open")) full_at=SPACE_OPEN;
            else if (!strcmp(argv[5],"write")) full_at=SPACE_WRITE;
            else if (!strcmp(argv[5],"flush")) full_at=SPACE_FLUSH;
            else if (!strcmp(argv[5],"rename")) full_at=SPACE_RENAME;
            else return 1;
        }

        return offline_replay(api,argv[2],revision>1 && strcmp(relay_stage,"legacy"));
    }
    if (argc==4 && !strcmp(argv[1],"--usage")) {
        usage_line=argv[3];
        return offline_replay(api,argv[2],0);
    }
    if (argc==3 && !strcmp(argv[1],"--sungrid-offline")) {
        sungrid_offline=1;
        return offline_replay(api,argv[2],0);
    }
    if (argc==5 && !strcmp(argv[1],"--public")) {
        feed_dir=argv[3];
        catalog_case="public";
        game=argv[4];
        return offline_replay(api,argv[2],0);
    }
    if (argc==5 && !strcmp(argv[1],"--catalog")) {
        feed_dir=argv[3];
        catalog_case=argv[4];
        game="ricochet-2.crank";
        revision=2;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--manage")) {
        manage_case=argv[3];
        if (!strcmp(manage_case,"relay") || !strcmp(manage_case,"middle")) {
            revision=!strcmp(manage_case,"middle") ? 6 : 3;
            relay_stage="manage";
        } else if (!strcmp(manage_case,"last")) revision=1;
        else if (strcmp(manage_case,"cancel") && strcmp(manage_case,"changed") && strcmp(manage_case,"denied") &&
                 strcmp(manage_case,"unreadable") && strcmp(manage_case,"remove")) return 1;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--recovery")) {
        revision=2;
        recovery=argv[3];
        shorten=fault("short-backup");
        fail_rename=fault("backup-fail");
        if (fault("disk-full")) full_at=SPACE_WRITE;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--revision")) {
        shorten=!strcmp(argv[3],"short-save");
        fail_rename=!strcmp(argv[3],"failed-rename");
        if (shorten || fail_rename) {
            revision=2;
            return offline_replay(api,argv[2],0);
        }
        revision=!strcmp(argv[3],"updated") ? 2 : 1;
        return offline_replay(api,argv[2],strcmp(argv[3],"first")!=0);
    }
    if (argc==3 && (!strcmp(argv[1],"--offline") || !strcmp(argv[1],"--records")))
        return offline_replay(api,argv[2],!strcmp(argv[1],"--records"));
    if (argc==4 && (!strcmp(argv[1],"--dpad") || !strcmp(argv[1],"--relay") || !strcmp(argv[1],"--sungrid"))) {
        int (*steps)(void)=!strcmp(argv[1],"--sungrid") ? sungrid_steps :
                           !strcmp(argv[1],"--relay") ? relay_steps : vertical_steps;
        axis_path=argv[2];
        axis_name=strrchr(axis_path,'/');
        axis_name=axis_name ? axis_name+1 : axis_path;
        if (local_replay(api,"device/CrankHub.pdx/pdex.so",steps)) return 1;
        axis_path=NULL;
        return local_replay(api,argv[3],steps);
    }
    if (argc==3 && !strcmp(argv[1],"--starter")) return local_replay(api,argv[2],starter_steps);
    if (argc==3 && !strcmp(argv[1],"--bearing")) return local_replay(api,argv[2],bearing_steps);
    if (argc==3 && !strcmp(argv[1],"--tempo")) {
        if (tempo_start(api,"device/CrankHub.pdx/pdex.so",0)) return 1;
        return tempo_start(api,argv[2],1);
    }
    if (argc==3 && !strcmp(argv[1],"--lua-memory")) {
        memory_log=1;
        return ricochet_start(api,argv[2],0,0);
    }
    if (argc==3 && !strcmp(argv[1],"--ricochet")) {
        if (ricochet_start(api,"device/CrankHub.pdx/pdex.so",0,0)) return 1;
        return ricochet_start(api,argv[2],1,0);
    }
    if (argc==4 && !strcmp(argv[1],"--ricochet-state")) {
        for (int direct=0;direct<=1;direct++) {
            if (ricochet_start(api,argv[2+direct],direct,1)) return 1;
            if (ricochet_start(api,argv[2+direct],direct,-1)) return 1;
        }
        return 0;
    }
    if (argc==3 && !strcmp(argv[1],"--skywire")) return skywire_replay(api,NULL,argv[2]);
    if (argc==4 && !strcmp(argv[1],"--skywire-state")) return skywire_replay(api,argv[2],argv[3]);
    if (argc!=1) return 2;
    void *lib = dlopen("./device/CrankHub.pdx/pdex.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    int (*event)(PlaydateAPI *, PDSystemEvent, uint32_t) = dlsym(lib, "eventHandlerShim");
    assert(event);
    event(&api, kEventInit, 0);
    assert(callback(NULL) == 1);
    docked = 1;
    tap(kButtonA);
    uint8_t paused[PIXELS_BYTES];
    memcpy(paused,pixels,sizeof pixels);
    for (int i=0;i<60;i++) assert(callback(NULL) == 1);
    assert(live && disabled && !notes && !memcmp(paused,pixels,sizeof pixels));
    docked = 0;
    held = kButtonRight;
    for (int i=0;i<80;i++) assert(callback(NULL) == 1);
    assert(notes && memcmp(paused,pixels,sizeof pixels));
    held = 0;
    docked = 1;
    tap(kButtonB);
    assert(!live && !disabled);
    // Seed 17, stationary north-facing pilot loses in wave one.
    // Simulate 25 FPS, including a clock wrap and a long OS pause.
    docked = 0;
    degrees = 0;
    interval = 40;
    now = 17u-interval;
    tap(kButtonA);
    for (int i=0;i<400;i++) {
        if (i==50) {
            now += 10000;
            event(&api, kEventResume, 0);
        }
        assert(callback(NULL) == 1);
    }
    expect_digit(103,2); expect_digit(109,5);
    expect_digit(201,2); expect_digit(207,5);
    expect_digit(293,0); expect_digit(299,0); expect_digit(305,4); expect_digit(311,0);
    interval = 20;
    notes = 0;
    tap(kButtonA);
    assert(callback(NULL) == 1 && notes);
    event(&api, kEventTerminate, 0);
    assert(!live && !disabled);
    // Check platform resources on repeated game switches, even mid-play.
    event(&api, kEventInit, 0);
    for (int i=0;i<100;i++) {
        tap(kButtonRight);
        tap(kButtonA);
        assert(disabled && live);
        for (int j=0;j<12;j++) assert(callback(NULL)==1);
        tap(kButtonB);
        assert(!disabled && !live);
    }
    event(&api,kEventTerminate,0);
    // Discovery is deterministic, ignores invalid names and runs no game code.
    mounted=1;
    event(&api,kEventInit,0);
    assert(opened==2 && !handles && !live);
    tap(kButtonLeft);
    tap(kButtonA);
    assert(disabled && live && opened==3 && !handles);
    for (int i=0;i<120;i++) assert(callback(NULL)==1);
    tap(kButtonB);
    assert(!live && !disabled);
    tap(kButtonLeft);
    tap(kButtonA);
    assert(disabled && live && opened==4 && !handles);
    tap(kButtonB);
    // Loss of media and I/O errors must return to the same usable library.
    for (broken=1;broken<=2;broken++) {
        tap(kButtonA);
        assert(!live && !disabled && !handles);
        tap(kButtonB);
    }
    broken=0;
    tap(kButtonA);
    assert(live && disabled);
    event(&api,kEventTerminate,0);
    assert(!live && !disabled && !handles);
    mounted=0;
    // Abort mid-Lua, then complete a normal run and one with a short write.
    event(&api, kEventInit, 0);
    benchmarks();
    for (int i = 0; i < 700; i++) assert(callback(NULL) == 1);
    event(&api, kEventTerminate, 0);
    assert(logs == 2 && !closed);
    logs = 0;
    for (int pass = 1; pass <= 2; pass++) {
        failure = pass == 2;
        event(&api, kEventInit, 0);
        assert(callback);
        benchmarks();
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
