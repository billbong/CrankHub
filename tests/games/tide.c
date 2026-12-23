#include "tide.h"
#include "screen.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t pixels[PIXELS_BYTES];
static int capture;

static void save(const char *file) {
    if (!capture) return;
    FILE *f=fopen(file,"wb");
    assert(f);
    fputs("P4\n400 240\n",f);
    for (int y=0;y<240;y++) for (int x=0;x<50;x++) fputc(~pixels[y*STRIDE+x]&255,f);
    fclose(f);
}

static float aim(Tide *g) {
    float min=1e9f, angle=0;
    for (int i=0;i<FISH;i++) if (g->fish[i].type) {
        float x=g->fish[i].pos.x-g->player.x, y=g->fish[i].pos.y-g->player.y;
        float d=x*x+y*y;
        if (d<min) { min=d; angle=atan2f(x,-y)*57.29578f; }
    }
    return angle;
}

int main(int argc, char **argv) {
    capture=argc>1 && !strcmp(argv[1],"--frames");
    Tide g;
    for (int i=0;i<30;i++) {
        assert(tide_start(&g,42));
        tide_tick(&g,1,-1,90);
        assert(g.player.x>201 && g.player.x<202 && g.player.y<129);
        assert(g.rounds[0].life && g.rounds[0].vel.x>6 && fabsf(g.rounds[0].vel.y)<0.001f);
        tide_tick(&g,0,0,359);
        assert(g.aim.x<0 && g.aim.y<0);
        tide_draw(&g,pixels,1);
        tide_stop(&g);
        assert(!g.script.live);
    }
    assert(tide_start(&g,17));
    for (int i=0;i<3000 && g.scene!=LOST;i++) {
        if (g.scene==REFIT) tide_refit(&g,1);
        tide_tick(&g,0,0,0);
        if (i==575) { tide_draw(&g,pixels,0); save("build/horde.pbm"); }
    }
    assert(g.scene==LOST);
    tide_draw(&g,pixels,0);
    save("build/lost.pbm");
    tide_stop(&g);
    for (int run=0;run<8;run++) {
        assert(tide_start(&g,run+1));
        for (int i=0;i<6000 && g.scene!=LOST && g.scene!=WON;i++) {
            if (g.scene==REFIT) {
                tide_draw(&g,pixels,0);
                if (g.wave==1 && !run) save("build/refit.pbm");
                tide_refit(&g,g.wave==2);
            }
            float angle=aim(&g);
            tide_tick(&g,0,0,angle);
            if (i%10==0) tide_draw(&g,pixels,0);
            if (!run && g.wave==4 && g.age==170) save("build/boss.pbm");
            assert(g.health>=0 && g.health<=HULL && g.charge<8);
        }
        if (!run) {
            tide_draw(&g,pixels,0); save("build/won.pbm");
            printf("Autopilot: scene=%d wave=%d kills=%d score=%d script_peak=%zu\n",
                   g.scene,g.wave,g.kills,g.score,g.script.peak);
        }
        assert(g.scene==WON);
        int score=g.score;
        tide_continue(&g);
        assert(g.scene==SAIL && g.wave==1 && g.health==HULL && g.voyage==2);
        assert(g.score==score && !g.spread && !g.rapid && g.damage==1);
        tide_salvo(&g);
        tide_tick(&g,0,0,0);
        assert(g.salvo==174 && g.cue==BURST);
        tide_salvo(&g);
        assert(g.salvo==174);
        for (int i=0;i<300;i++) tide_tick(&g,0,0,aim(&g));
        assert(g.scene==SAIL && g.score>score);
        tide_stop(&g);
        assert(!g.script.live);
    }
    puts("Blacktide movement, aim, defeat, refits, victory and teardown passed");
}
