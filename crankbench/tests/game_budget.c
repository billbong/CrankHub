// Linux host game work only, without SDK callbacks or display transfer.
#define _POSIX_C_SOURCE 200809L
#include "cart.h"
#include "screen.h"
#include "session.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) exit(2);
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}

static int compare(const void *a,const void *b) {
    uint64_t x=*(const uint64_t *)a,y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}

// Keep the original Undertow input stream. Lantern takes all three detours.
enum { DIVE=123*8+93*4 };
static Input inputs[DIVE];

static int route_inputs(int locks) {
    const struct { int ticks,dx,dy,angle; } legs[]={
        {112,1,0,90},{1,0,0,90},{56,1,0,90},{32,0,1,180},{32,0,-1,0},
        {104,1,0,90},{56,0,1,180},{40,1,0,90},{40,-1,0,270},{64,0,1,180},
        {1,0,0,225},{104,-1,0,270},{32,0,-1,0},{32,0,1,180},{112,-1,0,270},{1,0,0,355}
    };
    if (locks) {
        const int route[][4]={
            {40,1,0,0},{40,0,-1,0},{40,0,1,0},{36,1,0,0},{1,0,0,90},
            {84,1,0,0},{40,0,-1,0},{1,0,0,0},{40,0,1,0},{32,1,0,0},{1,0,0,0},
            {48,0,1,0},{16,1,0,0},{1,0,0,0},{8,0,-1,0},{68,1,0,0},{1,0,0,180},
            {92,1,0,0},{176,-1,0,0},{40,0,-1,0},{1,0,0,0},{192,-1,0,0},{1,0,0,0}
        };
        int count=0;
        for (size_t i=0;i<sizeof route/sizeof *route;i++) for (int j=0;j<route[i][0];j++) {
            assert(count<DIVE);
            inputs[count++]=(Input){.angle=route[i][3],.dx=route[i][1],.dy=route[i][2],.a=route[i][0]==1};
        }
        return count;
    }
    int count=0;
    for (size_t j=0;j<sizeof legs/sizeof *legs;j++) for (int k=0;k<legs[j].ticks;k++) {
        assert(count<DIVE);
        inputs[count++]=(Input){.angle=legs[j].angle,.dx=legs[j].dx,.dy=legs[j].dy,.a=legs[j].ticks==1};
    }
    return count;
}

int main(int argc,char **argv) {
    int sail=argc==2 && !strcmp(argv[1],"lantern");
    int locks=argc==2 && !strcmp(argv[1],"lockmere");
    assert(locks || sail || (argc==2 && !strcmp(argv[1],"undertow")));
    const char *file=locks ? "lockmere-2.crank" : sail ? "lantern-2.crank" : "undertow-3.crank";
    char path[64];
    snprintf(path,sizeof path,"build/%s",file);
    static uint8_t bytes[PACKAGE_LIMIT+1],pixels[PIXELS_BYTES];
    Package game;
    FILE *f=fopen(path,"rb");
    assert(f);
    size_t size=fread(bytes,1,sizeof bytes,f);
    assert(feof(f) && !ferror(f) && !fclose(f));
    assert(package_parse(&game,bytes,size,file));
    puts("host_run,active_frames,p50_us,p95_us,p99_us,max_us,max_draw_work,peak_lua_bytes");
    const int route[]={104,70,110,96,79,103,96,87,106,74,126,71};
    int active=(sail || locks ? route_inputs(locks) : DIVE)-1; // Exclude the results overlay.
    if (!sail && !locks) for (int i=0;i<DIVE;i++) inputs[i].angle=route[i<984 ? i/123 : 8+(i-984)/93];
    for (int run=0;run<=6;run++) {
        Session s={0};
        Cue cue;
        uint64_t times[DIVE];
        unsigned work=0;
        assert(session_package(&s,&game,7));
        assert(session_frame(&s,(Input){0},pixels,&cue));
        for (int i=0;i<=active;i++) {
            Input input=inputs[i];
            input.ms=20u*(i+1);
            uint64_t start=ns();
            int ok=session_frame(&s,input,pixels,&cue);
            uint64_t elapsed=ns()-start;
            assert(ok && s.phase==(i==active ? WON : SAIL));
            if (i<active) {
                times[i]=elapsed;
                unsigned used=CART_WORK-s.game.lua.work;
                if (used>work) work=used;
            }
        }
        assert(s.score==(locks ? 1000 : sail ? 1200 : 1800));
        size_t peak=s.game.lua.peak;
        assert(session_close(&s));
        if (!run) continue;
        qsort(times,active,sizeof *times,compare);
        printf("%d,%d,%.3f,%.3f,%.3f,%.3f,%u,%zu\n",run,active,times[active/2]/1e3,
               times[active*95/100]/1e3,times[active*99/100]/1e3,times[active-1]/1e3,work,peak);
    }
}
