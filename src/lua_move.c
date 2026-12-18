#include <lua.h>
#include "tide.h"
#include "cart.h"
#include <stdlib.h>
#include <string.h>

// One protected call per frame. Slots 1 and 2 hold the function and flat table.
static const char movement[] =
    "local t, crank, n, w, h = ...\n"
    "for i = 1, n*4, 4 do\n"
    "  t[i] = (t[i] + t[i+2] + crank + w) % w\n"
    "  t[i+1] = (t[i+1] + t[i+3] + h) % h\n"
    "end";

static const char *reader(lua_State *L, void *ud, size_t *len) {
    (void)L;
    const char **source = ud;
    const char *chunk = *source;
    *len = chunk ? strlen(chunk) : 0;
    *source = NULL;
    return chunk;
}

static int move_all(lua_State *L) {
    World *world = lua_touserdata(L, lua_upvalueindex(1));
    native_move(world, (int)lua_tointeger(L, 1));
    return 0;
}

void *lua_track(void *ud, void *ptr, size_t old, size_t size) {
    LuaMove *rt = ud;
    if (!ptr) old = 0; // Lua passes a type tag for new objects.
    if (!size) {
        free(ptr);
        rt->live -= old;
        return NULL;
    }
    if (rt->limit && size > rt->limit-(rt->live-old)) return NULL;
    void *next = realloc(ptr, size);
    if (next) {
        rt->live = rt->live - old + size;
        if (rt->live > rt->peak) rt->peak = rt->live;
    }
    return next;
}

int lua_begin(LuaMove *rt, World *w, int batch) {
    *rt = (LuaMove){0};
    lua_State *L = rt->state = lua_newstate(lua_track, rt);
    const char *source = batch ? "local move, crank = ...; move(crank)" : movement;
    if (!L || lua_load(L, reader, &source, "move", "t") != LUA_OK) return 0;
    if (batch) {
        // The enclosing Run must remain at a stable address until lua_end.
        lua_pushlightuserdata(L, w);
        lua_pushcclosure(L, move_all, 1);
        return 1;
    }
    lua_createtable(L, ACTORS * 4, 0);
    for (int i = 0; i < ACTORS; i++) {
        const Body *b = &w->actors[i];
        lua_pushinteger(L, b->x);  lua_rawseti(L, 2, i * 4 + 1);
        lua_pushinteger(L, b->y);  lua_rawseti(L, 2, i * 4 + 2);
        lua_pushinteger(L, b->vx); lua_rawseti(L, 2, i * 4 + 3);
        lua_pushinteger(L, b->vy); lua_rawseti(L, 2, i * 4 + 4);
    }
    return 1;
}

int lua_batch(LuaMove *rt, int crank) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, crank);
    return lua_pcall(L, 2, 0, 0) == LUA_OK;
}

int lua_advance(LuaMove *rt, int crank) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, crank);
    lua_pushinteger(L, ACTORS);
    lua_pushinteger(L, WIDTH);
    lua_pushinteger(L, HEIGHT);
    return lua_pcall(L, 5, 0, 0) == LUA_OK;
}

void lua_export_positions(LuaMove *rt, World *w) {
    lua_State *L = rt->state;
    for (int i = 0; i < ACTORS; i++) {
        lua_rawgeti(L, 2, i * 4 + 1);
        lua_rawgeti(L, 2, i * 4 + 2);
        w->actors[i].x = (int)lua_tointeger(L, -2);
        w->actors[i].y = (int)lua_tointeger(L, -1);
        lua_pop(L, 2);
    }
}

void lua_end(LuaMove *rt) {
    if (rt->state) lua_close(rt->state);
    rt->state = NULL;
}

static const char chase[] =
    "local t, target, n, w, h = ...\n"
    "for i=0,n-1 do\n"
    "  local j = i*4+1\n"
    "  if t[j+2] > 0 then t[j+2] = t[j+2]-1 else\n"
    "    local x,y = t[j],t[j+1]\n"
    "    if x < target then x=x+1 elseif x > target then x=x-1 end\n"
    "    if y < 120 then y=y+1 elseif y > 120 then y=y-1 end\n"
    "    if x == target and y == 120 then\n"
    "      x,y = (x+173+i)%w, (y+89+i)%h\n"
    "      t[j+2],t[j+3] = 6+i%13,t[j+3]+1\n"
    "    end\n"
    "    t[j],t[j+1] = x,y\n"
    "  end\n"
    "end";

int lua_arena_begin(LuaMove *rt, const Arena *a) {
    *rt = (LuaMove){0};
    lua_State *L = rt->state = lua_newstate(lua_track, rt);
    const char *source = chase;
    if (!L || lua_load(L, reader, &source, "chase", "t") != LUA_OK) return 0;
    lua_createtable(L, ENEMIES * FIELDS, 0);
    for (int i = 0; i < ENEMIES; i++)
        for (int j = 0; j < FIELDS; j++) {
            lua_pushinteger(L, a->slots[i][j]);
            lua_rawseti(L, 2, i * FIELDS + j + 1);
        }
    return 1;
}

int lua_arena_step(LuaMove *rt, int target) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, target);
    lua_pushinteger(L, ENEMIES);
    lua_pushinteger(L, WIDTH);
    lua_pushinteger(L, HEIGHT);
    return lua_pcall(L, 5, 0, 0) == LUA_OK;
}

void lua_arena_export(LuaMove *rt, Arena *a) {
    lua_State *L = rt->state;
    for (int i = 0; i < ENEMIES; i++)
        for (int j = 0; j < FIELDS; j++) {
            lua_rawgeti(L, 2, i * FIELDS + j + 1);
            a->slots[i][j] = (int)lua_tointeger(L, -1);
            lua_pop(L, 1);
        }
}

// No Lua objects cross the SDK boundary. Read four integers per spawn group.
int wave_start(LuaMove *rt) {
    const char *source =
#include "waves.inc"
    ;
    *rt = (LuaMove){0};
    lua_State *L = rt->state = lua_newstate(lua_track, rt);
    return L && lua_load(L, reader, &source, "blacktide", "t") == LUA_OK;
}

int wave_next(LuaMove *rt, int wave, int time, int event, int *out) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushinteger(L, wave);
    lua_pushinteger(L, time);
    lua_pushinteger(L, event);
    if (lua_pcall(L, 3, 4, 0) != LUA_OK) return 0;
    for (int i = 0; i < 4; i++) out[i] = (int)lua_tointeger(L, i + 2);
    lua_settop(L, 1);
    return out[0] >= 1 && out[0] <= 4 && out[1] > 0 && out[1] <= 8 && out[2] > 0;
}
