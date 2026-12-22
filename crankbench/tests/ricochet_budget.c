// Linux host only. Synthetic input timestamps never drive the measurement timer.
#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include "ink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { FRAMES=100, RUNS=6 };
static uint8_t pixels[PIXELS_BYTES], reference[FRAMES][PIXELS_BYTES];

static uint64_t ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) exit(2);
    return (uint64_t)t.tv_sec*1000000000 + t.tv_nsec;
}

static int compare(const void *a,const void *b) {
    uint64_t x=*(const uint64_t *)a, y=*(const uint64_t *)b;
    return (x>y)-(x<y);
}

static unsigned over(const uint64_t *times,int count,unsigned rate) {
    unsigned misses=0;
    for (int i=0;i<count;i++) misses+=times[i]>1000000000u/rate;
    return misses;
}

static int replay(const Package *package,int run) {
    Session session={0};
    Cue cue;
    uint64_t times[FRAMES];
    if (!session_package(&session,package,7)) return 0;
    int ok=session_frame(&session,(Input){0},pixels,&cue);
    for (int i=1;ok && i<=FRAMES;i++) {
        Input in={.ms=20u*i,.a=i==1,.dx=i>=37 && i<=65};
        uint64_t start=run ? ns() : 0;
        ok=session_frame(&session,in,pixels,&cue);
        if (run) times[i-1]=ns()-start;
        // Serve, break a brick, then catch the returning ball with the paddle.
        Cue expected=i==1 ? REPAIR : i==36 || i==73 ? SINK : SILENT;
        if (!ok || session.phase!=SAIL || session.score!=(i<36 ? 0 : 100) ||
            cue!=expected || (run && memcmp(pixels,reference[i-1],sizeof pixels))) {
            fprintf(stderr,"Ricochet replay diverged at run %d tick %d, score %d cue %d\n",
                    run,i,session.score,cue);
            ok=0;
        }
        if (!run) memcpy(reference[i-1],pixels,sizeof pixels);
    }
    if (!session_close(&session) || !ok) return 0;
    if (run) {
        qsort(times,FRAMES,sizeof *times,compare);
        printf("%d,%d,%.3f,%.3f,%.3f,%.3f,%u,%u\n",run,FRAMES,
               times[49]/1e3,times[94]/1e3,times[98]/1e3,times[99]/1e3,
               over(times,FRAMES,50),over(times,FRAMES,30));
    }
    return 1;
}

static int check_budgets(void) {
    const uint64_t edges[]={20000000,20000001,33333333,33333334};
    const uint64_t mixed[]={34000000,20000000,21000000,33000000,104000000,20000000};
    return over(edges,4,50)==3 && over(edges,4,30)==1 &&
           over(mixed,6,50)==4 && over(mixed,6,30)==2;
}

int main(int argc,char **argv) {
    if (!check_budgets()) {
        fputs("Incorrect host budget counts\n",stderr);
        return 1;
    }
    if (argc==2 && !strcmp(argv[1],"--check-budgets")) {
        puts("Synthetic budget boundaries and mixed durations passed");
        return 0;
    }
    if (argc!=1) return 2;
    static uint8_t bytes[PACKAGE_LIMIT+1];
    Package package;
    FILE *file=fopen("build/ricochet-1.crank","rb");
    if (!file) return 1;
    size_t size=fread(bytes,1,sizeof bytes,file);
    int complete=feof(file) && !ferror(file);
    if (fclose(file) || !complete || !package_parse(&package,bytes,size,"ricochet-1.crank")) return 1;
    puts("host_ricochet_synthetic_run,frames,p50_us,p95_us,p99_us,max_us,over_50hz_budget,over_30hz_budget");
    for (int run=0;run<=RUNS;run++) if (!replay(&package,run)) return 1;
    return 0;
}
