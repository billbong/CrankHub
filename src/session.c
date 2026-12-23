#include "session.h"
#include "cart.h"
#include "ink.h"
#include <string.h>

// The address of a live session must remain stable for Lua's allocator.
int session_close(Session *s) {
    if (!s->active) return 1;
    LuaRuntime *rt=s->id==BLACKTIDE ? &s->game.tide.script : &s->game.lua;
    lua_end(rt);
    int clean=rt->live==0;
    memset(s,0,sizeof *s);
    return clean;
}

int session_start(Session *s, GameId id, unsigned seed) {
    if (s->active || (unsigned)id>=GAME_COUNT) return 0;
    memset(s,0,sizeof *s);
    s->id=id;
    s->active=1;
    int ok=id==BLACKTIDE ? tide_start(&s->game.tide,seed) : moon_open(&s->game.lua,seed);
    if (!ok) session_close(s);
    return ok;
}

int session_package(Session *s,const Package *p,unsigned seed) {
    if (s->active || !p) return 0;
    memset(s,0,sizeof *s);
    s->id=GAME_COUNT;
    s->package=p;
    s->active=1;
    if (cart_package(&s->game.lua,p,seed)) return 1;
    session_close(s);
    return 0;
}

void session_resume(Session *s) {
    s->clock.running=0;
    s->pressed=0;
}

static int advance(Session *s,Input in,Cue *sound) {
    if (s->phase==REFIT && in.ms-s->scene_ms>=200 && in.horizontal) {
        tide_refit(&s->game.tide,in.horizontal>0);
        s->phase=SAIL;
        *sound=REPAIR;
    }
    if (in.docked || s->phase!=SAIL) {
        session_resume(s);
        return 1;
    }
    // A real press on the first frame after wake/undock has no tick yet.
    s->pressed|=in.a;
    FrameClock *c=&s->clock;
    if (!c->running) {
        c->last=in.ms;
        c->running=1;
        return 1;
    }
    unsigned gap=in.ms-c->last;
    c->last=in.ms;
    c->pending+=gap>80 ? 80 : gap;
    while (c->pending>=20 && s->phase==SAIL) {
        Cue cue;
        if (s->id==BLACKTIDE) {
            Tide *g=&s->game.tide;
            if (s->pressed) tide_salvo(g);
            tide_tick(g,in.dx,in.dy,in.angle);
            s->phase=g->scene;
            cue=g->cue;
            s->score=g->score;
        } else {
            int result,note;
            if (!cart_tick(&s->game.lua,in.angle,s->pressed,in.dx,in.dy,&result,&note,&s->score)) return 0;
            s->phase=result==2 ? WON : result==1 ? LOST : SAIL;
            cue=(Cue)note;
        }
        s->pressed=0;
        c->pending-=20;
        if (cue>*sound) *sound=cue;
    }
    if (s->phase!=SAIL) {
        s->scene_ms=in.ms;
        c->running=c->pending=0;
    }
    return 1;
}

static void overlay(const Session *s) {
    box(40,58,320,124,0);
    box(43,61,314,118,1);
    box(46,64,308,112,0);
    if (s->phase==SAIL) {
        centered(80,"UNDOCK TO PLAY",2,1);
        centered(112,s->package ? s->package->cover.hint : "CRANK TO CATCH STARS",2,1);
        centered(150,s->package ? "B   BACK TO HUB" : "A  WIDEN SHIELD     B  HUB",1,1);
    } else {
        centered(78,s->phase==WON ? (s->package ? "ALL CLEAR" : "ORBIT CLEAR") : "SIGNAL LOST",3,1);
        text(126,111,"SCORE",2,1); number(201,111,s->score,6,2,1);
        line(108,141,292,141,1);
        centered(159,"A   RETRY     B   HUB",1,1);
    }
}

int session_frame(Session *s,Input in,uint8_t *pixels,Cue *sound) {
    *sound=SILENT;
    if (!s->active) return 0;
    if (s->id==BLACKTIDE && s->phase==WON && in.a) {
        tide_continue(&s->game.tide);
        s->phase=SAIL;
        in.a=0;
        *sound=REPAIR;
    }
    if ((s->phase==WON || s->phase==LOST) && in.a) {
        in.a=0; // Retry consumes this edge.
        GameId id=s->id;
        const Package *p=s->package;
        GameMemory memory=p ? s->game.lua.memory : (GameMemory){0};
        unsigned milestone=p ? s->game.lua.milestone : 0;
        if (!session_close(s)) return 0;
        if (!(p ? session_package(s,p,in.ms) : session_start(s,id,in.ms))) return 0;
        if (p) {
            s->game.lua.milestone=milestone;
            if (s->game.lua.memory.version!=memory.version) return 0;
            s->game.lua.memory=memory;
        }
    }
    if (!advance(s,in,sound)) return 0;
    if (s->id==BLACKTIDE) {
        Tide *g=&s->game.tide;
        tide_draw(g,pixels,in.docked);
    } else {
        if (!cart_draw(&s->game.lua,pixels)) return 0;
        if (in.docked || s->phase!=SAIL) overlay(s);
    }
    return 1;
}
