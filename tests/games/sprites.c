#include "cart.h"
#include "ink.h"
#include <assert.h>
#include <stdio.h>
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

static void invalid(void) {
    const char *init[]={
        "sprite(0,1,'#')","sprite(17,1,'#')","sprite(1,0,'#')","sprite(1,256,'#')",
        "sprite(1,1)","sprite(2,1,'#')","sprite(1,1,'?')","sprite(1,1,'#','..')",
        "sprite(1,1,'#',{})","sprite(1,1,'.................')",
        "sprite(1,1,'.','.','.','.','.','.','.','.','.')",
        "local p='#' for i=1,8 do p=p..p end for i=1,65 do sprite(16,1,p) end",
        "hitcircles(0,0,1,1,1,1)"
    };
    const char *update[]={
        "sprite(1,1,'.')","blit(s,0,0)","hitboxes(0,0,1,1,0,0,0,1)",
        "hitcircles(0,0,201,0,0,1)","hitcircles(1.5,0,0,0,0,1)",
        "sweepcircle(0,0,0,0,0,0,0,201)","sweepcircle(0,0,801,0,0,0,0,1)",
        "sweepcircle(0,0,1,1,1,1,1)","sweepcircle(0,0,1.5,1,1,1,1,1)",
        "for i=1,256 do sweepcircle(0,0,1,1,1,1,1,1) end hitcircles(0,0,0,1,1,1)",
        "hitcircles(800,480,0,0,0,-1)",
        "for i=1,257 do hitboxes(0,0,1,1,0,0,1,1) end"
    };
    const char *draw[]={
        "sprite(1,1,'.')","hitboxes(0,0,1,1,0,0,1,1)","blit({},0,0)",
        "sweepcircle(0,0,10,10,1,5,5,1)",
        "blit(s,801,0)","blit(s,0,0/0)","for i=1,938 do blit(s,0,0) end"
    };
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
    invalid();
    puts("Sprite clipping, layering, tick animation, contact boundaries, limits and teardown passed");
}
