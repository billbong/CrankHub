#include "cart.h"
#include "ink.h"
#include <lua.h>
#include <math.h>
#include <string.h>

// The Lua core is linked without standard libraries on the device.
static const char moon[] = {
#include "moon.inc"
};

static void stop(lua_State *L) {
    // Raising nil needs no string allocation when memory is exhausted.
    lua_pushnil(L);
    lua_error(L);
}

static void timeout(lua_State *L,lua_Debug *ar) {
    (void)ar;
    stop(L);
}

static LuaRuntime *charge(lua_State *L,unsigned cost) {
    void *ud;
    lua_getallocf(L,&ud);
    LuaRuntime *rt=ud;
    if (!rt->drawing || cost>rt->work) stop(L);
    rt->work-=cost;
    return rt;
}

static double numeric(lua_State *L,int i,double low,double high) {
    if (lua_type(L,i)!=LUA_TNUMBER) stop(L);
    double n=lua_tonumber(L,i);
    if (!(n>=low && n<=high)) stop(L);
    return n;
}
#define X ((int)numeric(L,1,-800,800))
#define Y ((int)numeric(L,2,-480,480))
#define U(i,m) ((int)numeric(L,i,0,m))
static int l_line(lua_State *L) {
    charge(L,1700);
    line(X,Y,(int)numeric(L,3,-800,800),(int)numeric(L,4,-480,480),U(5,1)); return 0;
}
static int l_rect(lua_State *L) {
    int w=U(3,400),h=U(4,240);
    charge(L,64+w*h);
    box(X,Y,w,h,U(5,1)); return 0;
}
static int l_disc(lua_State *L) {
    int r=U(3,200);
    charge(L,64+4*r*r);
    disc(X,Y,r,U(4,1)); return 0;
}
static int l_ring(lua_State *L) {
    int r=U(3,200);
    charge(L,64+8*r);
    ring(X,Y,r,U(4,1)); return 0;
}
static int l_label(lua_State *L) {
    if (lua_type(L,3)!=LUA_TSTRING || lua_rawlen(L,3)>66) stop(L);
    int scale=(int)numeric(L,4,1,4);
    charge(L,64+42*scale*scale*lua_rawlen(L,3));
    text(X,Y,lua_tostring(L,3),scale,1);
    return 0;
}
static int l_digits(lua_State *L) {
    charge(L,4096);
    number(X,Y,U(3,999999),U(4,6),U(5,4),1); return 0;
}
static int l_polar(lua_State *L) {
    float a=(float)numeric(L,1,-3600,3600)*.017453293f;
    int r=U(2,240);
    lua_pushinteger(L,200+(int)(r*sinf(a)));
    lua_pushinteger(L,120-(int)(r*cosf(a)));
    return 2;
}
static int l_arc(lua_State *L) {
    float start=(float)numeric(L,1,-3600,3600);
    int w=U(2,180),r=U(3,200),thick=U(4,10);
    charge(L,256*(2*w+1));
    for (int i=-w;i<=w;i++) {
        float a=(start+i)*.017453293f;
        disc(200+(int)(r*sinf(a)),120-(int)(r*cosf(a)),thick/2,1);
    }
    return 0;
}
static int l_stamp(lua_State *L) {
    int x=X,y=Y,z=(int)numeric(L,3,1,4);
    const uint8_t *stamp=charge(L,600*z*z)->stamp;
    if (!stamp) stop(L);
    for (int i=0;i<512;i++) if (stamp[i/8] & (128>>(i%8)))
        box(x+(i%32)*z,y+(i/32)*z,z,z,1);
    return 0;
}
#undef X
#undef Y
#undef U

typedef struct { const char *data; size_t length; } Chunk;
static const char *source(lua_State *L,void *data,size_t *len) {
    (void)L;
    Chunk *chunk=data;
    *len=chunk->length;
    chunk->length=0;
    return *len ? chunk->data : NULL;
}

// A game can only advance its own in-memory unlock during update.
// Persistence and publisher verification belong to the Hub.
static int l_milestone(lua_State *L) {
    void *ud;
    lua_getallocf(L,&ud);
    LuaRuntime *rt=ud;
    if (!rt->updating) stop(L);
    if (lua_gettop(L)) {
        if (lua_gettop(L)!=1 || !lua_isinteger(L,1)) stop(L);
        lua_Integer n=lua_tointeger(L,1);
        if (n<0 || n>4095) stop(L);
        if ((unsigned)n>rt->milestone) rt->milestone=(unsigned)n;
    }
    lua_pushinteger(L,rt->milestone);
    return 1;
}

static int init(lua_State *L) {
    Chunk *chunk=lua_touserdata(L,1);
    lua_register(L,"line",l_line); lua_register(L,"rect",l_rect);
    lua_register(L,"disc",l_disc); lua_register(L,"ring",l_ring);
    lua_register(L,"label",l_label); lua_register(L,"digits",l_digits);
    lua_register(L,"polar",l_polar); lua_register(L,"arc",l_arc);
    lua_register(L,"stamp",l_stamp);
    lua_register(L,"milestone",l_milestone);
    if (lua_load(L,source,chunk,"game","t")!=LUA_OK) return lua_error(L);
    lua_pushvalue(L,2);
    lua_call(L,1,2);
    return 2;
}

int cart_open(LuaRuntime *rt,const char *src,size_t bytes,unsigned seed) {
    *rt=(LuaRuntime){.limit=CART_HEAP};
    if (!src || bytes==0 || bytes>SOURCE_LIMIT) return 0;
    lua_State *L=rt->state=lua_newstate(lua_track,rt);
    if (!L) return 0;
    Chunk chunk={src,bytes};
    lua_pushcfunction(L,init);
    lua_pushlightuserdata(L,&chunk);
    lua_pushinteger(L,seed);
    lua_sethook(L,timeout,LUA_MASKCOUNT,CART_STEPS);
    if (lua_pcall(L,2,2,0)!=LUA_OK || !lua_isfunction(L,1) || !lua_isfunction(L,2)
        || lua_iscfunction(L,1) || lua_iscfunction(L,2)) {
        lua_end(rt);
        return 0;
    }
    return 1;
}

int cart_package(LuaRuntime *rt,const Package *p,unsigned seed) {
    if (!cart_open(rt,p->source,p->length,seed)) return 0;
    rt->stamp=p->cover.stamp;
    return 1;
}

int moon_open(LuaRuntime *rt,unsigned seed) {
    return cart_open(rt,moon,sizeof moon,seed);
}

int cart_tick(LuaRuntime *rt,float angle,int a,int dx,int dy,int *result,int *cue,int *score) {
    lua_State *L=rt->state;
    lua_pushvalue(L,1);
    lua_pushnumber(L,angle);
    lua_pushboolean(L,a);
    lua_pushinteger(L,dx);
    lua_pushinteger(L,dy);
    lua_sethook(L,timeout,LUA_MASKCOUNT,CART_STEPS);
    rt->updating=1;
    int status=lua_pcall(L,4,3,0);
    rt->updating=0;
    if (status!=LUA_OK) return 0;
    if (!lua_isinteger(L,3) || !lua_isinteger(L,4) || !lua_isinteger(L,5)) return 0;
    lua_Integer r=lua_tointeger(L,3), c=lua_tointeger(L,4), s=lua_tointeger(L,5);
    lua_settop(L,2);
    if (r<0 || r>2 || c<0 || c>6 || s<0 || s>999999) return 0;
    *result=(int)r;
    *cue=(int)c;
    *score=(int)s;
    return 1;
}

int cart_draw(LuaRuntime *rt,uint8_t *pixels) {
    lua_State *L=rt->state;
    canvas(pixels,0);
    lua_pushvalue(L,2);
    rt->work=CART_WORK;
    rt->drawing=1;
    lua_sethook(L,timeout,LUA_MASKCOUNT,CART_STEPS);
    int ok=lua_pcall(L,0,0,0)==LUA_OK;
    rt->drawing=0;
    return ok;
}
