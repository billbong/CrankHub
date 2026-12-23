#include "cart.h"
#include "ink.h"
#include <assert.h>
#include <stdio.h>
#include <lua.h>
#include <string.h>

static void clipping(void) {
    const InkRow rows[]={{0xaaaa,0x8888},{0xffff,0x6996},{0x7ffe,0x1122}};
    uint8_t expected[PIXELS_BYTES],actual[PIXELS_BYTES];
    // Compare the byte path to a pixel oracle including the 2 padding bytes.
    const int ys[]={-3,-2,-1,0,237,238,239,240};
    for (unsigned j=0;j<sizeof ys/sizeof *ys;j++) for (int x=-16;x<=400;x++) {
        canvas(expected,j%2);
        for (int i=0;i<3;i++) for (int k=0;k<16;k++) {
            int bit=0x8000>>k;
            if (rows[i].mask&bit) dot(x+k,ys[j]+i,rows[i].white&bit);
        }
        canvas(actual,j%2);
        blit(x,ys[j],rows,3);
        assert(!memcmp(expected,actual,sizeof actual));
    }
}

static void animation(void) {
    const char *code=
        "local base=sprite(4,1,'####') local top=sprite(4,2,'.X.#','X.#.') "
        "return function() "
        "if hitboxes(-2,0,2,2,0,0,1,1) or not hitboxes(-1,0,2,2,0,1,1,1) "
        "or not hitcircles(-3,4,3,0,0,2) or hitcircles(-3,4,3,0,0,1) "
        "or not sweepcircle(0,0,100,0,4,50,10,6) or sweepcircle(0,0,100,0,4,50,11,6) "
        "or not sweepcircle(100,100,0,0,0,50,50,0) or sweepcircle(0,0,1,1,0,2,2,0) "
        "or not sweepcircle(0,0,0,0,2,3,4,3) or sweepcircle(0,0,0,0,2,3,4,2) "
        "or not sweepcircle(-800,-480,800,480,0,0,0,0) "
        "or sweepcircle(-800,-480,800,480,200,-800,480,200) "
        "or not sweepcircle(0,0,30,40,1,-3,-4,4) or sweepcircle(0,0,30,40,1,-3,-4,3) "
        "or not sweepcircle(0,0,30,40,1,33,44,4) or sweepcircle(0,0,30,40,1,33,44,3) "
        "or not hitcircles(0,0,0,0,0,0) then fail() end return 0,0,0 end,"
        "function() blit(base,6,0) blit(top,6,0) blit(top,0,1) end";
    uint8_t pixels[PIXELS_BYTES];
    for (int pass=0;pass<50;pass++) {
        LuaRuntime rt;
        assert(cart_open(&rt,code,strlen(code),7));
        for (int t=0;t<=8;t++) {
            int r,c,s;
            if (t) assert(cart_tick(&rt,0,0,0,0,&r,&c,&s));
            if (t==3) continue; // Catch-up without drawing.
            for (int i=0;i<2;i++) {
                assert(cart_draw(&rt,pixels));
                assert(pixels[0]==(t%4<2 ? 2 : 1) && pixels[1]==0xc0);
                assert(pixels[STRIDE]==(t%4<2 ? 0x10 : 0x20));
            }
        }
        lua_end(&rt);
        assert(!rt.live);
    }
}

// Exercise both clipped tile edges and the Lua lifetime of anonymous sprites.
static void scrolling(void) {
    const char *code=
        "saveformat(65535) local cells='A' for i=1,12 do cells=cells..cells end "
        "local m=tilemap(64,cells,sprite(1,1,'#')) local x,y=0,0 "
        "return function(_,a) "
        "if tileat(m,-1,0)~=-1 or tileat(m,1023,1023)~=1 or tileat(m,1024,0)~=-1 then fail() end "
        "x,y=201,121 if a then x,y=4096,4096 end "
        "memory(1,-2147483648) memory(64,2147483647) "
        "if memory(1)~=-2147483648 or memory(64)~=2147483647 then fail() end "
        "return 0,0,0 end,function() local u,v=viewport(m,x,y) "
        "if x==201 and (u~=1 or v~=1) or x==4096 and (u~=624 or v~=784) then fail() end end";
    LuaRuntime rt;
    assert(cart_open(&rt,code,strlen(code),9));
    assert(rt.memory.version==65535);
    for (int i=0;i<3;i++) {
        uint8_t pixels[PIXELS_BYTES],expected[PIXELS_BYTES];
        int r,c,s;
        if (i) assert(cart_tick(&rt,0,i==2,0,0,&r,&c,&s));
        lua_gc(rt.state,LUA_GCCOLLECT);
        assert(cart_draw(&rt,pixels));
        canvas(expected,0);
        for (int j=i==1 ? 15 : 0;j<HEIGHT;j+=16)
            for (int k=i==1 ? 15 : 0;k<WIDTH;k+=16) dot(k,j,1);
        assert(!memcmp(pixels,expected,sizeof pixels));
    }
    lua_end(&rt);
    assert(!rt.live);
}

static void invalid(void) {
    const char *init[]={
        "migrate(1,1,0,1)","saveformat(2) migrate(2,1,0,1)",
        "saveformat(2) migrate(1,65,0,1)","saveformat(2) migrate(1,1,2,1)",
        "saveformat(3) migrate(1,1,0,1) migrate(2,2,0,1)",
        "saveformat(0)","saveformat(65536)","saveformat(1) saveformat(2)","memory(1)",
        "tilemap(0,'A',s)","tilemap(1,'B',s)","tilemap(2,'A',s)","tilemap(1,'A',{})",
        "local m=tilemap(1,'A',s) tilemap(1,'A',m)",
        "local a='A' for i=1,13 do a=a..a end tilemap(128,a,s)",
        "sprite(0,1,'#')","sprite(17,1,'#')","sprite(1,0,'#')","sprite(1,256,'#')",
        "sprite(1,1)","sprite(2,1,'#')","sprite(1,1,'?')","sprite(1,1,'#','..')",
        "sprite(1,1,'#',{})","sprite(1,1,'.................')",
        "sprite(1,1,'.','.','.','.','.','.','.','.','.')",
        "local p='#' for i=1,8 do p=p..p end for i=1,65 do sprite(16,1,p) end",
        "hitcircles(0,0,1,1,1,1)"
    };
    const char *update[]={
        "saveformat(1)","memory(1)","tileat(s,0,0)","viewport(s,0,0)","tilemap(1,'A',s)",
        "sprite(1,1,'.')","blit(s,0,0)","hitboxes(0,0,1,1,0,0,0,1)",
        "hitcircles(0,0,201,0,0,1)","hitcircles(1.5,0,0,0,0,1)",
        "sweepcircle(0,0,0,0,0,0,0,201)","sweepcircle(0,0,801,0,0,0,0,1)",
        "sweepcircle(0,0,1,1,1,1,1)","sweepcircle(0,0,1.5,1,1,1,1,1)",
        "for i=1,256 do sweepcircle(0,0,1,1,1,1,1,1) end hitcircles(0,0,0,1,1,1)",
        "hitcircles(800,480,0,0,0,-1)",
        "for i=1,257 do hitboxes(0,0,1,1,0,0,1,1) end"
    };
    const char *draw[]={
        "memory(1,5)","saveformat(1)","viewport(s,0,0)","tilemap(1,'A',s)",
        "sprite(1,1,'.')","hitboxes(0,0,1,1,0,0,1,1)","blit({},0,0)",
        "sweepcircle(0,0,10,10,1,5,5,1)",
        "blit(s,801,0)","blit(s,0,0/0)","for i=1,938 do blit(s,0,0) end"
    };
    const char *bad_words[]={"memory(0)","memory(65)","memory(1,2147483648)",
        "memory(1,-2147483649)","memory(1,1.5)","memory(1,{})","memory(1,0,0)"};
    for (unsigned i=0;i<sizeof bad_words/sizeof *bad_words;i++) {
        char code[200];
        LuaRuntime rt;
        int r,c,s;
        snprintf(code,sizeof code,"saveformat(1) return function() %s return 0,0,0 end,function() end",bad_words[i]);
        assert(cart_open(&rt,code,strlen(code),7));
        assert(!cart_tick(&rt,0,0,0,0,&r,&c,&s));
        lua_end(&rt);
        assert(!rt.live);
    }
    const char **cases[]={init,update,draw};
    const size_t counts[]={sizeof init/sizeof *init,sizeof update/sizeof *update,sizeof draw/sizeof *draw};
    for (int phase=0;phase<3;phase++) for (size_t i=0;i<counts[phase];i++) {
        LuaRuntime rt;
        uint8_t pixels[PIXELS_BYTES];
        char code[512];
        const char *bad=cases[phase][i];
        snprintf(code,sizeof code,"local s=sprite(1,1,'................') %s "
                 "return function() %s return 0,0,0 end,function() %s end",
                 phase==0 ? bad : "",phase==1 ? bad : "",phase==2 ? bad : "");
        int r,c,s;
        assert(cart_open(&rt,code,strlen(code),7)==(phase!=0));
        if (phase==1) assert(!cart_tick(&rt,0,0,0,0,&r,&c,&s));
        if (phase==2) assert(!cart_draw(&rt,pixels));
        lua_end(&rt);
        assert(!rt.live && rt.peak<=CART_HEAP);
    }
}

void sprite_tests(void) {
    clipping();
    animation();
    scrolling();
    invalid();
    puts("Sprite clipping, layering, tick animation, contact boundaries, limits and teardown passed");
}
