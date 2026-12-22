// Linux host game work only, without SDK callbacks or display transfer.
#define _POSIX_C_SOURCE 200809L
#include "cart.h"
#include "screen.h"
#include "session.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) exit(2);
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}

static int compare(const void *a,const void *b) {
    uint64_t x=*(const uint64_t *)a,y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}

int main(void) {
    static uint8_t bytes[PACKAGE_LIMIT+1],pixels[PIXELS_BYTES];
    Package game;
    FILE *f=fopen("build/undertow-2.crank","rb");
    assert(f);
    size_t size=fread(bytes,1,sizeof bytes,f);
    assert(feof(f) && !ferror(f) && !fclose(f));
    assert(package_parse(&game,bytes,size,"undertow-2.crank"));
    puts("host_run,active_frames,p50_us,p95_us,p99_us,max_us,max_draw_work,peak_lua_bytes");
    const int route[]={104,70,110,96,79,103,96,87,106,74,126,71};
    enum { ACTIVE=123*8+93*4-1 }; // Exclude the results overlay.
    for (int run=0;run<=6;run++) {
        Session s={0};
        Cue cue;
        uint64_t times[ACTIVE];
        unsigned work=0;
        assert(session_package(&s,&game,7));
        assert(session_frame(&s,(Input){0},pixels,&cue));
        for (int i=0;i<=ACTIVE;i++) {
            Input input={.ms=20u*(i+1),.angle=route[i<984 ? i/123 : 8+(i-984)/93]};
            uint64_t start=ns();
            int ok=session_frame(&s,input,pixels,&cue);
            uint64_t elapsed=ns()-start;
            assert(ok && s.phase==(i==ACTIVE ? WON : SAIL));
            if (i<ACTIVE) {
                times[i]=elapsed;
                unsigned used=CART_WORK-s.game.lua.work;
                if (used>work) work=used;
            }
        }
        assert(s.score==1800);
        size_t peak=s.game.lua.peak;
        assert(session_close(&s));
        if (!run) continue;
        qsort(times,ACTIVE,sizeof *times,compare);
        printf("%d,%d,%.3f,%.3f,%.3f,%.3f,%u,%zu\n",run,ACTIVE,times[ACTIVE/2]/1e3,
               times[ACTIVE*95/100]/1e3,times[ACTIVE*99/100]/1e3,times[ACTIVE-1]/1e3,work,peak);
    }
}
