#include "cart.h"
#include "ink.h"
#include <lua.h>
#include <math.h>
#include <string.h>

// The Lua core is linked without standard libraries on the device.
static const char moon[] = {
#include "moon.inc"
};

static int arg(lua_State *L,int index,int bound) {
    lua_Integer n=lua_tointeger(L,index);
    return n>=-bound && n<=bound ? (int)n : 0;
}
#define X arg(L,1,800)
#define Y arg(L,2,480)
static int l_line(lua_State *L) {
    line(X,Y,arg(L,3,800),arg(L,4,480),arg(L,5,1)); return 0;
}
static int l_rect(lua_State *L) {
    box(X,Y,arg(L,3,400),arg(L,4,240),arg(L,5,1)); return 0;
}
static int l_disc(lua_State *L) {
    disc(X,Y,arg(L,3,200),arg(L,4,1)); return 0;
}
static int l_ring(lua_State *L) {
    ring(X,Y,arg(L,3,200),arg(L,4,1)); return 0;
}
static int l_label(lua_State *L) {
    const char *s=lua_tostring(L,3);
    if (s && strlen(s)<=66) text(X,Y,s,arg(L,4,4),1);
    return 0;
}
static int l_digits(lua_State *L) {
    number(X,Y,arg(L,3,999999),arg(L,4,6),arg(L,5,4),1); return 0;
}
static int l_polar(lua_State *L) {
    float a=(float)lua_tonumber(L,1)*.017453293f;
    int r=arg(L,2,240);
    lua_pushinteger(L,200+(int)(r*sinf(a)));
    lua_pushinteger(L,120-(int)(r*cosf(a)));
    return 2;
}
static int l_arc(lua_State *L) {
    float start=(float)lua_tonumber(L,1);
    int w=arg(L,2,180),r=arg(L,3,200),thick=arg(L,4,10);
    for (int i=-w;i<=w;i++) {
        float a=(start+i)*.017453293f;
        disc(200+(int)(r*sinf(a)),120-(int)(r*cosf(a)),thick/2,1);
    }
    return 0;
}
#undef X
#undef Y

typedef struct { const char *data; size_t length; } Chunk;
static const char *source(lua_State *L,void *data,size_t *len) {
    (void)L;
    Chunk *chunk=data;
    *len=chunk->length;
    chunk->length=0;
    return *len ? chunk->data : NULL;
}

static int init(lua_State *L) {
    Chunk *chunk=lua_touserdata(L,1);
    lua_register(L,"line",l_line); lua_register(L,"rect",l_rect);
    lua_register(L,"disc",l_disc); lua_register(L,"ring",l_ring);
    lua_register(L,"label",l_label); lua_register(L,"digits",l_digits);
    lua_register(L,"polar",l_polar); lua_register(L,"arc",l_arc);
    if (lua_load(L,source,chunk,"game","t")!=LUA_OK) return lua_error(L);
    lua_pushvalue(L,2);
    lua_call(L,1,2);
    return 2;
}

int cart_open(LuaMove *rt,const char *src,size_t bytes,unsigned seed) {
    *rt=(LuaMove){0};
    lua_State *L=rt->state=lua_newstate(lua_track,rt);
    if (!L) return 0;
    Chunk chunk={src,bytes};
    lua_pushcfunction(L,init);
    lua_pushlightuserdata(L,&chunk);
    lua_pushinteger(L,seed);
    if (lua_pcall(L,2,2,0)!=LUA_OK || !lua_isfunction(L,1) || !lua_isfunction(L,2)) {
        lua_end(rt);
        return 0;
    }
    return 1;
}

int moon_open(LuaMove *rt,unsigned seed) {
    return cart_open(rt,moon,sizeof moon,seed);
}

int cart_tick(LuaMove *rt,float angle,int a,int *result,int *cue,int *score) {
    lua_State *L=rt->state;
    lua_pushvalue(L,1);
    lua_pushnumber(L,angle);
    lua_pushboolean(L,a);
    if (lua_pcall(L,2,3,0)!=LUA_OK) return 0;
    if (!lua_isinteger(L,3) || !lua_isinteger(L,4) || !lua_isinteger(L,5)) return 0;
    *result=(int)lua_tointeger(L,3);
    *cue=(int)lua_tointeger(L,4);
    *score=(int)lua_tointeger(L,5);
    lua_settop(L,2);
    return *result>=0 && *result<=2 && *cue>=0 && *cue<=6 && *score>=0;
}

int cart_draw(LuaMove *rt,uint8_t *pixels) {
    lua_State *L=rt->state;
    canvas(pixels,0);
    lua_pushvalue(L,2);
    return lua_pcall(L,0,0,0)==LUA_OK;
}
