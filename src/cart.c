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

static const char sprite_type;

static LuaRuntime *runtime(lua_State *L) {
    void *ud;
    lua_getallocf(L,&ud);
    return ud;
}

static LuaRuntime *charge(lua_State *L,unsigned cost) {
    LuaRuntime *rt=runtime(L);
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

// Immutable native rows live in the cartridge's tracked Lua heap.
typedef struct {
    uint8_t height, frames, period;
    InkRow rows[];
} Sprite;

static int integer(lua_State *L,int i,int low,int high) {
    if (!lua_isinteger(L,i)) stop(L);
    lua_Integer n=lua_tointeger(L,i);
    if (n<low || n>high) stop(L);
    return (int)n;
}

static int l_sprite(lua_State *L) {
    LuaRuntime *rt=runtime(L);
    int count=lua_gettop(L)-2;
    if (rt->updating || rt->drawing || count<1 || count>8) stop(L);
    int width=integer(L,1,1,16),period=integer(L,2,1,255);
    size_t size=lua_rawlen(L,3);
    if (!size || size>16u*width || size%width || size*count>rt->work) stop(L);
    rt->work-=size*count;
    int height=(int)size/width;
    size_t bytes=sizeof(Sprite)+height*count*sizeof(InkRow);
    Sprite *s=lua_newuserdatauv(L,bytes,0);
    memset(s,0,bytes);
    s->height=height;
    s->frames=count;
    s->period=period;
    for (int f=0;f<count;f++) {
        if (lua_type(L,f+3)!=LUA_TSTRING || lua_rawlen(L,f+3)!=size) stop(L);
        const char *data=lua_tostring(L,f+3);
        for (size_t i=0;i<size;i++) {
            if (data[i]=='.') continue;
            InkRow *row=&s->rows[f*height+i/width];
            unsigned bit=0x8000u>>(i%width);
            row->mask|=bit;
            if (data[i]=='#') row->white|=bit;
            else if (data[i]!='X') stop(L);
        }
    }
    lua_rawgetp(L,LUA_REGISTRYINDEX,&sprite_type);
    lua_setmetatable(L,-2);
    return 1;
}

static void *handle(lua_State *L,int index,const char *type) {
    if (lua_type(L,index)!=LUA_TUSERDATA || !lua_getmetatable(L,index)) stop(L);
    lua_rawgetp(L,LUA_REGISTRYINDEX,type);
    if (!lua_rawequal(L,-1,-2)) stop(L);
    lua_pop(L,2);
    return lua_touserdata(L,index);
}

static int l_blit(lua_State *L) {
    if (lua_gettop(L)!=3) stop(L);
    const Sprite *s=handle(L,1,&sprite_type);
    LuaRuntime *rt=charge(L,64+16*s->height);
    unsigned frame=rt->ticks/s->period%s->frames;
    blit(integer(L,2,-800,800),integer(L,3,-480,480),s->rows+frame*s->height,s->height);
    return 0;
}

static void contact(lua_State *L,int args) {
    LuaRuntime *rt=runtime(L);
    if (!rt->updating || !rt->work || lua_gettop(L)!=args) stop(L);
    rt->work--;
}

// Palette sprites are pinned by the map's Lua uservalue. The map and all
// native backing storage die with the session and count against CART_HEAP.
static const char map_type;
enum { TILE=16, MAP_CELLS=4096, PALETTE=8 };
typedef struct {
    int width,height;
    const Sprite *tiles[PALETTE];
    uint8_t cells[];
} Map;

static int l_tilemap(lua_State *L) {
    LuaRuntime *rt=runtime(L);
    int count=lua_gettop(L)-2;
    if (rt->updating || rt->drawing || count<1 || count>PALETTE ||
        lua_type(L,2)!=LUA_TSTRING) stop(L);
    int width=integer(L,1,1,128);
    size_t n;
    const char *cells=lua_tolstring(L,2,&n);
    if (!n || n>MAP_CELLS || n%width || n/width>128 || n>rt->work) stop(L);
    rt->work-=n;
    Map *map=lua_newuserdatauv(L,sizeof(Map)+n,1);
    map->width=width;
    map->height=(int)n/width;
    lua_createtable(L,count,0);
    for (int i=0;i<count;i++) {
        map->tiles[i]=handle(L,i+3,&sprite_type);
        lua_pushvalue(L,i+3);
        lua_rawseti(L,-2,i+1);
    }
    lua_setiuservalue(L,-2,1);
    for (size_t i=0;i<n;i++) {
        int tile=cells[i]=='.' ? 0 : cells[i]-'A'+1;
        if (cells[i]!='.' && (tile<1 || tile>count)) stop(L);
        map->cells[i]=(uint8_t)tile;
    }
    lua_rawgetp(L,LUA_REGISTRYINDEX,&map_type);
    lua_setmetatable(L,-2);
    return 1;
}

static int l_tileat(lua_State *L) {
    contact(L,3);
    const Map *m=handle(L,1,&map_type);
    int x=integer(L,2,-4096,4096),y=integer(L,3,-4096,4096);
    lua_pushinteger(L,x<0 || y<0 || x>=m->width*TILE || y>=m->height*TILE ?
        -1 : m->cells[y/TILE*m->width+x/TILE]);
    return 1;
}

static int origin(int center,int world,int span) {
    if (world<=span || center<=span/2) return 0;
    return center+span/2>world ? world-span : center-span/2;
}

static int l_viewport(lua_State *L) {
    if (lua_gettop(L)!=3) stop(L);
    const Map *m=handle(L,1,&map_type);
    int x=origin(integer(L,2,-4096,4096),m->width*TILE,WIDTH);
    int y=origin(integer(L,3,-4096,4096),m->height*TILE,HEIGHT);
    int endx=(x+WIDTH+TILE-1)/TILE,endy=(y+HEIGHT+TILE-1)/TILE;
    if (endx>m->width) endx=m->width;
    if (endy>m->height) endy=m->height;
    LuaRuntime *rt=charge(L,320*(endx-x/TILE)*(endy-y/TILE));
    for (int j=y/TILE;j<endy;j++) for (int i=x/TILE;i<endx;i++) {
        unsigned index=m->cells[j*m->width+i];
        if (!index) continue;
        const Sprite *s=m->tiles[index-1];
        unsigned f=rt->ticks/s->period%s->frames;
        blit(i*TILE-x,j*TILE-y,s->rows+f*s->height,s->height);
    }
    lua_pushinteger(L,x);
    lua_pushinteger(L,y);
    return 2;
}

static int l_saveformat(lua_State *L) {
    LuaRuntime *rt=runtime(L);
    if (rt->drawing || rt->updating || rt->memory.version || lua_gettop(L)!=1) stop(L);
    rt->memory.version=integer(L,1,1,65535);
    return 0;
}

// Destination slots are sequential. No Lua runs inside a disk transaction.
static int l_migrate(lua_State *L) {
    LuaRuntime *rt=runtime(L);
    Migration *m=&rt->migration;
    if (rt->drawing || rt->updating || lua_gettop(L)!=4 ||
        rt->memory.version<2 || m->count>=GAME_WORDS) stop(L);
    unsigned from=integer(L,1,1,(int)rt->memory.version-1);
    if (m->from && from!=m->from) stop(L);
    m->from=from;
    unsigned i=m->count++;
    m->fields[i].source=integer(L,2,1,GAME_WORDS)-1;
    m->fields[i].low=integer(L,3,INT32_MIN,INT32_MAX);
    m->fields[i].high=integer(L,4,m->fields[i].low,INT32_MAX);
    return 0;
}

static int l_memory(lua_State *L) {
    LuaRuntime *rt=runtime(L);
    int count=lua_gettop(L);
    if (!rt->updating || !rt->memory.version || (count!=1 && count!=2)) stop(L);
    int at=integer(L,1,1,GAME_WORDS)-1;
    if (count==2) rt->memory.words[at]=integer(L,2,INT32_MIN,INT32_MAX);
    lua_pushinteger(L,rt->memory.words[at]);
    return 1;
}

static int l_hitboxes(lua_State *L) {
    contact(L,8);
    int x=integer(L,1,-800,800),y=integer(L,2,-480,480);
    int w=integer(L,3,1,400),h=integer(L,4,1,240);
    int u=integer(L,5,-800,800),v=integer(L,6,-480,480);
    int a=integer(L,7,1,400),b=integer(L,8,1,240);
    lua_pushboolean(L,x<u+a && u<x+w && y<v+b && v<y+h);
    return 1;
}

static int l_hitcircles(lua_State *L) {
    contact(L,6);
    int dx=integer(L,1,-800,800)-integer(L,4,-800,800);
    int dy=integer(L,2,-480,480)-integer(L,5,-480,480);
    int r=integer(L,3,0,200)+integer(L,6,0,200);
    lua_pushboolean(L,dx*dx+dy*dy<=r*r);
    return 1;
}

// Distance from a stationary centre to a closed line segment. The coordinate
// limits bound dot products below 4 million. Squared products need int64_t.
static int l_sweepcircle(lua_State *L) {
    contact(L,8);
    int x=integer(L,1,-800,800),y=integer(L,2,-480,480);
    int dx=integer(L,3,-800,800)-x,dy=integer(L,4,-480,480)-y;
    int px=integer(L,6,-800,800)-x,py=integer(L,7,-480,480)-y;
    int radius=integer(L,5,0,200)+integer(L,8,0,200);
    int projection=px*dx+py*dy,length2=dx*dx+dy*dy;
    if (projection>0 && projection<length2) {
        int64_t cross=px*dy-py*dx;
        lua_pushboolean(L,cross*cross<=(int64_t)radius*radius*length2);
    } else {
        if (projection>0) { px-=dx; py-=dy; }
        lua_pushboolean(L,px*px+py*py<=radius*radius);
    }
    return 1;
}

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
    LuaRuntime *rt=runtime(L);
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
    lua_newtable(L);
    lua_rawsetp(L,LUA_REGISTRYINDEX,&sprite_type);
    lua_newtable(L);
    lua_rawsetp(L,LUA_REGISTRYINDEX,&map_type);
    lua_register(L,"tilemap",l_tilemap);
    lua_register(L,"tileat",l_tileat);
    lua_register(L,"viewport",l_viewport);
    lua_register(L,"saveformat",l_saveformat);
    lua_register(L,"memory",l_memory);
    lua_register(L,"migrate",l_migrate);
    lua_register(L,"sprite",l_sprite); lua_register(L,"blit",l_blit);
    lua_register(L,"hitboxes",l_hitboxes); lua_register(L,"hitcircles",l_hitcircles);
    lua_register(L,"sweepcircle",l_sweepcircle);
    lua_register(L,"stamp",l_stamp);
    lua_register(L,"milestone",l_milestone);
    if (lua_load(L,source,chunk,"game","t")!=LUA_OK) return lua_error(L);
    lua_pushvalue(L,2);
    lua_call(L,1,2);
    return 2;
}

int cart_open(LuaRuntime *rt,const char *src,size_t bytes,unsigned seed) {
    *rt=(LuaRuntime){.limit=CART_HEAP,.work=CART_SPRITE_PIXELS};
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
    rt->work=CART_CONTACTS;
    rt->updating=1;
    int status=lua_pcall(L,4,3,0);
    rt->updating=0;
    if (status!=LUA_OK) return 0;
    if (!lua_isinteger(L,3) || !lua_isinteger(L,4) || !lua_isinteger(L,5)) return 0;
    lua_Integer r=lua_tointeger(L,3), c=lua_tointeger(L,4), s=lua_tointeger(L,5);
    lua_settop(L,2);
    if (r<0 || r>2 || c<0 || c>6 || s<0 || s>999999) return 0;
    rt->ticks++;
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
