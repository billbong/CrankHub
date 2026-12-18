#include "arcade.h"
#include "cart.h"
#include "session.h"
#include "ink.h"
#include <assert.h>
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

static void library(void) {
    Arcade a={0};
    for (int i=0;i<65;i++) {
        assert(browse(&a,(Input){.docked=1})==STAY);
        arcade_draw(&a,pixels);
        if (i==39) save("build/boot.pbm");
    }
    assert(a.page==LIBRARY && a.selected==BLACKTIDE);
    save("build/arcade.pbm");
    browse(&a,(Input){.angle=350});
    browse(&a,(Input){.angle=10});
    assert(a.selected==BLACKTIDE);
    browse(&a,(Input){.angle=57});
    assert(a.selected==MOONSHIFT);
    for (int i=0;i<30;i++) {
        browse(&a,(Input){.angle=57});
        arcade_draw(&a,pixels);
    }
    assert(!a.offset);
    save("build/second.pbm");
    assert(browse(&a,(Input){.a=1})==PLAY);
    home(&a,1);
    assert(a.page==LAUNCH_ERROR);
    browse(&a,(Input){.b=1});
    browse(&a,(Input){.angle=300});
    assert(a.selected==MOONSHIFT);
    browse(&a,(Input){.docked=1,.horizontal=-1});
    assert(a.selected==BLACKTIDE);
    browse(&a,(Input){.b=1});
    assert(a.page==OPTIONS);
    browse(&a,(Input){.a=1});
    browse(&a,(Input){.vertical=1});
    browse(&a,(Input){.a=1});
    assert(a.mute && a.still);
    browse(&a,(Input){.b=1});
    browse(&a,(Input){.horizontal=1});
    assert(!a.offset && a.selected==MOONSHIFT);
    // A clipped span must touch exactly its intended pixels, including byte edges.
    for (int x=-10;x<=400;x++) for (int w=1;w<=18;w++) {
        canvas(pixels,0);
        box(x,0,w,1,1);
        for (int i=0;i<STRIDE*8;i++)
            assert(!!(pixels[i/8] & (128>>(i%8)))==(i>=x && i<x+w && i<WIDTH));
    }
}

static void sessions(void) {
    Session s={0};
    Cue cue;
    assert(!session_start(&s,GAME_COUNT,42));
    for (int pass=0;pass<=100;pass++) {
        GameId id=pass%2 ? MOONSHIFT : BLACKTIDE;
        assert(session_start(&s,id,7));
        assert(!session_start(&s,id,7));
        assert(s.phase==SAIL && !s.clock.running && !s.score);
        Input in={.ms=UINT32_MAX-10,.angle=153};
        for (int i=0;i<90;i++) {
            assert(session_frame(&s,in,pixels,&cue));
            in.ms+=20;
            if (i==45 && pass==1) save("build/moon.pbm");
        }
        assert(s.clock.avg_fps==50 && s.clock.low_fps==50 && s.clock.max_ms==20);
        in.docked=1;
        assert(session_frame(&s,in,pixels,&cue));
        assert(cue==SILENT);
        in.ms+=30000;
        in.docked=0;
        assert(session_frame(&s,in,pixels,&cue));
        assert(s.clock.frames==89 && s.clock.max_ms==20);
        assert(session_close(&s));
        assert(!s.active && !s.clock.pending && !s.pressed && !s.game.lua.state);
    }
}

static void moon(int win) {
    Session s={0};
    unsigned seed=7;
    int tick=0, angle=0;
    Cue cue;
    assert(session_start(&s,MOONSHIFT,seed));
    assert(session_frame(&s,(Input){0},pixels,&cue));
    for (int i=0;i<24 && s.phase==SAIL;i++) {
        seed=(seed*1664525u+1013904223u)&0x7fffffffu;
        angle=(angle+55+(seed>>8)%250)%360;
        int frames=84-i/8*14+(i ? 11 : 0);
        for (int j=0;j<frames;j++) {
            Input in={.ms=20u*++tick,.angle=win ? angle : (angle+180)%360,.a=j==0};
            assert(session_frame(&s,in,pixels,&cue));
        }
    }
    assert(s.phase==(win ? WON : LOST));
    assert(s.score==(win ? 1880 : 0));
    if (win) save("build/orbit.pbm");
    printf("Moonshift peak Lua allocation %zu bytes, score %d\n",s.game.lua.peak,s.score);
    assert(session_frame(&s,(Input){.a=1},pixels,&cue));
    assert(s.phase==SAIL && !s.score);
    assert(session_close(&s));
}

static void failures(void) {
    LuaMove rt;
    const char *bad[]={"?", "return 1,2", "return missing()"};
    for (int i=0;i<3;i++) {
        assert(!cart_open(&rt,bad[i],strlen(bad[i]),0));
        assert(!rt.live && !rt.state);
    }
    const char *fail="return function() missing() end, function() missing() end";
    assert(cart_open(&rt,fail,strlen(fail),0));
    int r,c,s;
    assert(!cart_draw(&rt,pixels));
    assert(!cart_tick(&rt,0,0,&r,&c,&s));
    lua_end(&rt);
    assert(!rt.live);
}

int main(int argc,char **argv) {
    capture=argc>1 && !strcmp(argv[1],"--frames");
    library();
    sessions();
    moon(0);
    moon(1);
    failures();
    puts("Hub navigation, 100 switches, Moonshift, retries and Lua failure checks passed");
}
