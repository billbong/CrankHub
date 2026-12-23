#include "arcade.h"
#include "cart.h"
#include "session.h"
#include "ink.h"
#include "starter.h"
#include <assert.h>
#include <lua.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sprite_tests(void);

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

#include "endurance.h"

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
    strcpy(a.usage,"GAMES 0 KIB / 32 MIB    SLOTS 0 / 20");
    strcpy(a.available,"32768 KIB FREE");
    arcade_draw(&a,pixels);
    save("build/options.pbm");
    assert(browse(&a,(Input){.a=1})==STAY && a.page==GAMES);
    assert(browse(&a,(Input){.a=1})==STAY && a.page==GAMES);
    assert(browse(&a,(Input){.b=1})==STAY && a.page==OPTIONS);
    browse(&a,(Input){.vertical=1});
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
        assert(!s.clock.pending && s.clock.last==in.ms-20);
        in.docked=1;
        assert(session_frame(&s,in,pixels,&cue));
        assert(cue==SILENT);
        in.ms+=30000;
        in.docked=0;
        assert(session_frame(&s,in,pixels,&cue));
        assert(!s.clock.pending && s.clock.last==in.ms);
        assert(session_close(&s));
        assert(!s.active && !s.clock.pending && !s.pressed && !s.game.lua.state);
    }
}

// An edge on undock/wake belongs to the first simulated tick. Retry and
// presses while paused belong to the host and must not fire in the game.
static void resume_input(void) {
    static const char source[]=
        "local count=0 return function(_,a) if a then count=count+1 end "
        "return 0,0,count end,function() end";
    Package p={.source=source,.length=sizeof source-1};
    Session s={0};
    Cue cue;
    assert(session_package(&s,&p,7));
    assert(session_frame(&s,(Input){.docked=1,.a=1},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=20},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=40},pixels,&cue) && !s.score);
    assert(session_frame(&s,(Input){.ms=60,.docked=1},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=80,.a=1},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=90},pixels,&cue) && !s.score);
    assert(session_frame(&s,(Input){.ms=160},pixels,&cue) && s.score==1);
    session_resume(&s);
    assert(session_frame(&s,(Input){.ms=400,.a=1},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=420},pixels,&cue) && s.score==2);
    s.phase=LOST;
    assert(session_frame(&s,(Input){.ms=440,.a=1},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=460},pixels,&cue) && !s.score);
    assert(session_close(&s));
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
    assert(s.phase==(win ? SAIL : LOST));
    assert(s.score==(win ? 1880 : 0));
    if (win) {
        save("build/orbit.pbm");
        for (int i=0;i<500 && s.phase==SAIL;i++)
            assert(session_frame(&s,(Input){.ms=20u*++tick},pixels,&cue));
        assert(s.phase==LOST);
    }
    printf("Moonshift peak Lua allocation %zu bytes, score %d\n",s.game.lua.peak,s.score);
    assert(session_frame(&s,(Input){.a=1},pixels,&cue));
    assert(s.phase==SAIL && !s.score);
    assert(session_close(&s));
}

static void failures(void) {
    LuaRuntime rt;
    const char *bad[]={"?", "return 1,2", "return missing()"};
    for (int i=0;i<3;i++) {
        assert(!cart_open(&rt,bad[i],strlen(bad[i]),0));
        assert(!rt.live && !rt.state);
    }
    const char *fail="return function() missing() end, function() missing() end";
    assert(cart_open(&rt,fail,strlen(fail),0));
    int r,c,s;
    assert(!cart_draw(&rt,pixels));
    assert(!cart_tick(&rt,0,0,0,0,&r,&c,&s));
    lua_end(&rt);
    assert(!rt.live);
}

static void limits(void) {
    LuaRuntime rt;
    int r,c,s;
    const char *unlock="return function() milestone(4095) return 0,0,milestone(1) end, function() end";
    assert(cart_open(&rt,unlock,strlen(unlock),7));
    assert(cart_tick(&rt,0,0,0,0,&r,&c,&s) && s==4095);
    lua_end(&rt);
    const char *rejected[]={
        "milestone(1) return function() end,function() end",
        "while true do end",
        "local s='12345678' for i=1,16 do s=s..s end",
        "rect(0,0,1,1,1)",
        "return rect,line",
        "return io.open,os.time"
    };
    for (unsigned i=0;i<sizeof rejected/sizeof rejected[0];i++) {
        assert(!cart_open(&rt,rejected[i],strlen(rejected[i]),7));
        assert(rt.peak<=CART_HEAP && !rt.live && !rt.state);
    }
    const char *broken[]={
        "return function() return 0,0,milestone(4096) end, function() end",
        "return function() return 0,0,milestone(-1) end, function() end",
        "return function() return 0,0,milestone(1.5) end, function() end",
        "return function() while true do end end, function() end",
        "return function() return 0,7,0 end, function() end",
        "return function() return 0,0,-1 end, function() end",
        "return function() rect(0,0,1,1,1) end, function() end",
        "return function() local t={} for i=1,4800 do t[i]=i end end, function() end"
    };
    for (unsigned i=0;i<sizeof broken/sizeof broken[0];i++) {
        assert(cart_open(&rt,broken[i],strlen(broken[i]),7));
        assert(!cart_tick(&rt,0,0,0,0,&r,&c,&s));
        lua_end(&rt);
        assert(!rt.live && rt.peak<=CART_HEAP);
    }
    const char *bad_draw[]={
        "return function() end, function() milestone(1) end",
        "return function() end, function() while true do end end",
        "return function() end, function() arc(0/0,5,5,5) end",
        "return function() end, function() stamp(0,0,4) end",
        "return function() end, function() for i=1,8 do rect(0,0,400,240,1) end end"
    };
    for (unsigned i=0;i<sizeof bad_draw/sizeof bad_draw[0];i++) {
        assert(cart_open(&rt,bad_draw[i],strlen(bad_draw[i]),7));
        assert(!cart_draw(&rt,pixels));
        lua_end(&rt);
        assert(!rt.live && rt.peak<=CART_HEAP);
    }
}

static void packages(void) {
    static uint8_t bytes[PACKAGE_LIMIT+1];
    Package p;
    Arcade a={.page=LIBRARY};
    const char *files[]={"tempo-1.crank","skywire-1.crank"};
    const char *bad[]={"","../abc-1.crank","a-0.crank","a-001.crank","a-1.crank/","foo.crank","a-1.crank.txt","a-10000.crank"};
    for (unsigned i=0;i<sizeof bad/sizeof bad[0];i++) assert(!package_name(bad[i]));
    for (int i=0;i<2;i++) {
        char path[80];
        snprintf(path,sizeof path,"build/%s",files[i]);
        FILE *file=fopen(path,"rb");
        assert(file);
        size_t n=fread(bytes,1,sizeof bytes,file);
        assert(feof(file) && !fclose(file));
        assert(!package_parse(&p,bytes,n,files[1-i]));
        for (size_t j=0;j<n;j++) assert(!package_parse(&p,bytes,j,files[i]));
        assert(!package_parse(&p,bytes,n+1,files[i]));
        assert(!package_parse(&p,bytes,sizeof bytes,files[i]));
        const int flips[]={0,4,5,6,8,12,28,38,56,64,128,(int)n-1};
        for (unsigned j=0;j<sizeof flips/sizeof flips[0];j++) {
            bytes[flips[j]]^=1;
            assert(!package_parse(&p,bytes,n,files[i]));
            bytes[flips[j]]^=1;
        }
        assert(package_parse(&p,bytes,n,files[i]));
        a.copies[a.count]=1;
        a.size[a.count]=a.total[a.count]=n;
        a.covers[a.count++]=p.cover;
        Session game={0};
        Cue sound;
        assert(session_package(&game,&p,7));
        assert(session_frame(&game,(Input){0},pixels,&sound));
        unsigned seed=7;
        int direction=0, step=0;
        for (int j=0;j<(i ? 18 : 8);j++) {
            seed=(seed*1664525u+1013904223u)&0x7fffffffu;
            direction=(direction+55+(seed>>8)%250)%360;
            float angle=i ? ((int)((seed>>10)%97)+39)*180.0f/174 : direction;
            int frames=i ? 0 : (58-j/4*7+(j ? 11 : 0));
            int prev=game.score;
            for (int k=0;k<(i ? 180 : frames);k++) {
                Input in={.angle=angle,.ms=20u*++step};
                assert(session_frame(&game,in,pixels,&sound));
                if (step==41) save(i ? "build/sky.pbm" : "build/tempo.pbm");
                if (i && game.score>prev) break;
            }
            assert(game.score>prev);
        }
        assert(game.phase==WON);
        printf("USB %s victory, score %d, peak %zu bytes\n",files[i],game.score,game.game.lua.peak);
        assert(session_frame(&game,(Input){.a=1},pixels,&sound));
        assert(game.package==&p && game.phase==SAIL && game.score==0);
        for (int k=1;k<550 && game.phase==SAIL;k++) {
            assert(session_frame(&game,(Input){.ms=20u*k},pixels,&sound));
        }
        assert(game.phase==LOST);
        assert(session_close(&game) && !game.active);
    }
    a.selected=GAME_COUNT+1;
    arcade_draw(&a,pixels);
    save("build/usb.pbm");
    assert(browse(&a,(Input){.horizontal=1})==STAY && a.selected==BLACKTIDE);
    assert(browse(&a,(Input){.vertical=1})==STAY && a.page==LIBRARY);
    assert(browse(&a,(Input){.horizontal=-1})==STAY && a.selected==GAME_COUNT+1);
    Input down={.vertical=1},ok={.a=1},right={.horizontal=1};
    Input back={.b=1},up={.vertical=-1};
    assert(browse(&a,down)==STAY && a.page==LIBRARY);
    assert(browse(&a,(Input){.vertical=-1,.a=1})==STAY && a.page==SOURCES && !a.option);
    assert(browse(&a,down)==STAY && a.option==1);
    assert(browse(&a,up)==STAY && !a.option);
    assert(browse(&a,ok)==DOWNLOAD);
    assert(browse(&a,back)==STAY && a.page==LIBRARY && a.selected==GAME_COUNT+1);
    assert(browse(&a,back)==STAY && a.page==OPTIONS);
    for (int i=0;i<3;i++) assert(browse(&a,up)==STAY && a.page==OPTIONS);
    assert(browse(&a,ok)==STAY && a.page==GAMES && a.cursor==1);
    assert(browse(&a,down)==STAY && !a.cursor);
    assert(browse(&a,up)==STAY && a.cursor==1);
    arcade_draw(&a,pixels);
    save("build/games.pbm");
    assert(browse(&a,ok)==INSPECT && a.page==DETAILS);
    strcpy(a.save,"SAVE R0001");
    strcpy(a.record,"BEST 001800    MILESTONE 2");
    arcade_draw(&a,pixels);
    save("build/details.pbm");
    assert(browse(&a,ok)==STAY && a.page==CONFIRM_REMOVE && !a.option);
    arcade_draw(&a,pixels);
    save("build/manage.pbm");
    assert(browse(&a,ok)==STAY && a.page==DETAILS);
    assert(browse(&a,ok)==STAY && browse(&a,right)==STAY);
    assert(browse(&a,(Input){.a=1,.b=1})==STAY && a.page==DETAILS);
    assert(browse(&a,ok)==STAY && !a.option);
    assert(browse(&a,(Input){.horizontal=1,.a=1})==STAY);
    assert(browse(&a,(Input){.horizontal=-1})==STAY && !a.option);
    assert(browse(&a,right)==STAY && browse(&a,ok)==REMOVE_CART);
    assert(a.selected==GAME_COUNT+1 && a.count==2);
}

// Preserve fractional ticks, cap catch-up and discard paused time.
static void fixed_step(const Package *p) {
    Session s={0};
    Cue cue;
    assert(session_package(&s,p,7));
    assert(session_frame(&s,(Input){.ms=12},pixels,&cue));
    assert(session_frame(&s,(Input){.ms=45},pixels,&cue));
    assert(s.clock.pending==13);
    assert(session_frame(&s,(Input){.ms=149},pixels,&cue));
    assert(s.clock.pending==13); // 104 ms gap capped to 4 whole steps.
    session_resume(&s);
    assert(session_frame(&s,(Input){.ms=10000},pixels,&cue));
    assert(s.clock.pending==13);
    assert(session_frame(&s,(Input){.ms=10007},pixels,&cue));
    assert(!s.clock.pending);
    assert(session_close(&s));
}

// Losing a ball keeps the VM. Retry after the third loss closes and reopens it.
static void ricochet_retries(const Package *p,int collect) {
    Session s={0};
    Cue cue;
    unsigned ms=0;
    assert(session_package(&s,p,7));
    assert(session_frame(&s,(Input){0},pixels,&cue));
    for (int round=1;round<=6;round++) {
        LuaRuntime *rt=&s.game.lua;
        lua_State *vm=rt->state;
        size_t start=rt->live, before[3]={0}, serve[3]={0};
        int launches=0, losses=0;
        for (int tick=1;tick<=1200 && s.phase==SAIL;tick++) {
            ms+=20;
            assert(session_frame(&s,(Input){.ms=ms,.a=tick%2},pixels,&cue));
            assert(rt->state==vm && rt->live>0 && rt->peak<=CART_HEAP);
            if (cue==REPAIR) {
                assert(launches==losses && launches<3);
                before[launches]=rt->live;
                if (collect) assert(lua_gc(vm,LUA_GCCOLLECT)==0);
                serve[launches++]=rt->live;
            } else if (cue==HURT) {
                assert(launches==losses+1);
                losses++;
            }
        }
        assert(s.phase==LOST && s.score==600 && losses==3);
        // Allow first-serve warmup. Compare equivalent post-GC checkpoints.
        if (collect) assert(serve[2]<=serve[1]);
        printf("Ricochet %s round %d Lua bytes: start %zu, before %zu/%zu/%zu, "
               "serves %zu/%zu/%zu, loss %zu, peak %zu\n",
               collect ? "full GC at serve" : "normal",round,start,
               before[0],before[1],before[2],serve[0],serve[1],serve[2],rt->live,rt->peak);
        if (round<6) {
            ms+=20;
            assert(session_frame(&s,(Input){.ms=ms,.a=1},pixels,&cue));
            assert(s.package==p && s.phase==SAIL && !s.score);
        }
    }
    assert(session_close(&s));
}

static void ricochet(void) {
    static uint8_t bytes[PACKAGE_LIMIT+1];
    Package p;
    Session s={0};
    Cue cue;
    FILE *f=fopen("build/ricochet-1.crank","rb");
    assert(f);
    size_t n=fread(bytes,1,sizeof bytes,f);
    assert(feof(f) && !fclose(f));
    assert(package_parse(&p,bytes,n,"ricochet-1.crank"));
    fixed_step(&p);
    ricochet_retries(&p,0);
    ricochet_retries(&p,1);
    assert(session_package(&s,&p,7));
    for (unsigned k=0;k<1200 && s.phase==SAIL;k++) {
        assert(session_frame(&s,(Input){.ms=20*k,.a=k%2},pixels,&cue));
        if (k==37) save("build/ricochet.pbm");
    }
    assert(s.phase==LOST && s.score>0);
    printf("Ricochet score %d, peak %zu bytes\n",s.score,s.game.lua.peak);
    assert(session_frame(&s,(Input){.a=1},pixels,&cue) && s.phase==SAIL && !s.score);
    assert(session_close(&s));
}

// Reuse the same session and package storage, as the device does between games.
static void cartridge_switches(void) {
    const char *files[]={"skywire-1.crank","ricochet-1.crank"};
    uint8_t bytes[PACKAGE_LIMIT+1];
    Session s={0};
    Package package;
    size_t start[2]={0}, playing[2]={0}, peak[2]={0};
    for (int run=0;run<100;run++) {
        int i=run%2;
        char path[64];
        snprintf(path,sizeof path,"build/%s",files[i]);
        FILE *file=fopen(path,"rb");
        assert(file);
        size_t n=fread(bytes,1,sizeof bytes,file);
        assert(feof(file) && !ferror(file) && !fclose(file));
        assert(package_parse(&package,bytes,n,files[i]));
        assert(session_package(&s,&package,7));
        LuaRuntime *rt=&s.game.lua;
        assert(rt->state && rt->live>0);
        if (rt->live>start[i]) start[i]=rt->live;
        for (unsigned tick=0;tick<=110;tick++) {
            Input in={.ms=20*tick,.angle=90,.a=tick==(i ? 1u : 90u),
                      .dx=i && tick>=37 && tick<=65};
            Cue cue;
            assert(session_frame(&s,in,pixels,&cue));
        }
        assert(s.active && s.phase==SAIL && s.score>0);
        assert(rt->live>0 && rt->peak>=rt->live && rt->peak<=CART_HEAP);
        if (rt->live>playing[i]) playing[i]=rt->live;
        if (rt->peak>peak[i]) peak[i]=rt->peak;
        // session_close checks live bytes after lua_close, before clearing s.
        if (!session_close(&s)) {
            fprintf(stderr,"Lua allocation imbalance after session %d (%s)\n",run+1,files[i]);
            exit(1);
        }
        assert(!s.active && !s.package && !rt->state);
    }
    for (int i=0;i<2;i++)
        printf("%s 50 sessions, max Lua bytes: start %zu, tick 110 %zu, peak %zu, after close 0\n",
               files[i],start[i],playing[i],peak[i]);
}

static int starter_input(Session *game) {
    Cue cue;
    for (int step=0;step<4;step++) {
        if (step && !session_frame(game,(Input){.ms=20u*(step+1),.a=starter_pressed(step)},pixels,&cue))
            return 0;
        if (!starter_pixels(pixels,step)) return 0;
        if (step==0) save("build/starter-before.pbm");
        if (step==1) save("build/starter-after.pbm");
    }
    puts("Starter: left, A moves right, release holds, A moves left");
    return 1;
}

// Reproducible mixed input across timer wrap, pause, slow frames and retry.
// A script fault must fail this replay even if both hosts would exit cleanly.
static void mixed_input(const Package *p,GameId id) {
    Session s={0};
    unsigned seed=0x291f3u,ms=UINT32_MAX-400;
    assert(p ? session_package(&s,p,seed) : session_start(&s,id,seed));
    for (int i=0;i<3000;i++) {
        seed=1664525u*seed+1013904223u;
        ms+=i%97==0 ? 115 : 8+(seed>>16)%24;
        if (i%617==616) { session_resume(&s); ms+=15000; }
        Input in={.ms=ms,.angle=((seed>>9)%3600)/10.0f,.docked=i%241<6,
                  .dx=(int)((seed>>12)%3)-1,.dy=(int)((seed>>19)%3)-1,
                  .a=s.phase!=SAIL || (seed>>28)==0,.horizontal=seed&1 ? 1 : -1};
        Cue cue;
        if (!session_frame(&s,in,pixels,&cue)) {
            fprintf(stderr,"Mixed input failed in %s at frame %d\n",p ? p->cover.id : "built-in",i);
            abort();
        }
        assert(cue>=SILENT && cue<=CHIME && s.clock.pending<20);
        for (int y=0;y<HEIGHT;y++) {
            assert(!pixels[y*STRIDE+50] && !pixels[y*STRIDE+51]);
        }
    }
    assert(session_close(&s));
}

// Run an author's trusted package through the same startup path as the hub.
static int check_game(const char *path,int starter,int mixed) {
    uint8_t bytes[PACKAGE_LIMIT+1];
    const char *name=strrchr(path,'/');
    name=name ? name+1 : path;
    FILE *file=fopen(path,"rb");
    if (!file) { perror(path); return 1; }
    size_t size=fread(bytes,1,sizeof bytes,file);
    int read_ok=feof(file) && !ferror(file);
    Package package;
    Session game={0};
    Cue cue;
    const char *failure=NULL;
    if (fclose(file) || !read_ok || !package_parse(&package,bytes,size,name))
        failure="invalid package or filename";
    else if (!session_package(&game,&package,7)) failure="Lua initialization failed";
    else if (!session_frame(&game,(Input){0},pixels,&cue)) failure="initial draw failed";
    else if (!session_frame(&game,(Input){.ms=20},pixels,&cue)) failure="first update or draw failed";
    else if (starter && !starter_input(&game)) failure="starter input check failed";
    if (!failure && mixed==2) endurance(&game,package.cover.id);
    size_t peak=game.game.lua.peak;
    if (!session_close(&game)) failure="Lua allocation imbalance";
    if (failure) {
        fprintf(stderr,"%s: %s\n",name,failure);
        return 1;
    }
    if (mixed==1) mixed_input(&package,GAME_COUNT);
    printf("%s: startup passed, package %zu bytes, host Lua peak %zu bytes\n",name,size,peak);
    return 0;
}

int main(int argc,char **argv) {
    if (argc>=3 && !strcmp(argv[1],"--endurance")) {
        capture=1;
        for (int i=2;i<argc;i++) if (check_game(argv[i],0,2)) return 1;
        return 0;
    }
    if (argc>=3 && !strcmp(argv[1],"--mixed")) {
        mixed_input(NULL,BLACKTIDE);
        mixed_input(NULL,MOONSHIFT);
        for (int i=2;i<argc;i++) if (check_game(argv[i],0,1)) return 1;
        printf("Mixed input: %d games, 3000 frames each, timer wrap and wake passed\n",argc-2+GAME_COUNT);
        return 0;
    }
    if (argc==3 && !strcmp(argv[1],"--check")) return check_game(argv[2],0,0);
    if (argc==3 && !strcmp(argv[1],"--starter")) {
        capture=1;
        return check_game(argv[2],1,0);
    }
    capture=argc>1 && !strcmp(argv[1],"--frames");
    library();
    sprite_tests();
    sessions();
    resume_input();
    moon(0);
    moon(1);
    failures();
    limits();
    packages();
    ricochet();
    cartridge_switches();
    puts("Hub navigation, 100 switches, Moonshift, retries and Lua failure checks passed");
}
