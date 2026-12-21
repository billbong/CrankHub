#include "lua_move.h"
#include <lua.h>

// One protected call per frame. Slots 1 and 2 hold the function and flat table.
static const char movement[] =
    "local t, crank, n, w, h = ...\n"
    "for i = 1, n*4, 4 do\n"
    "  t[i] = (t[i] + t[i+2] + crank + w) % w\n"
    "  t[i+1] = (t[i+1] + t[i+3] + h) % h\n"
    "end";

static int move_all(lua_State *L) {
    World *world = lua_touserdata(L, lua_upvalueindex(1));
    native_move(world, (int)lua_tointeger(L, 1));
    return 0;
}

int lua_begin(LuaRuntime *rt, World *w, int batch) {
    const char *source = batch ? "local move, crank = ...; move(crank)" : movement;
    if (!lua_load_builtin(rt, source, "move")) return 0;
    lua_State *L = rt->state;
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

int lua_batch(LuaRuntime *rt, int crank) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, crank);
    return lua_pcall(L, 2, 0, 0) == LUA_OK;
}

int lua_advance(LuaRuntime *rt, int crank) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, crank);
    lua_pushinteger(L, ACTORS);
    lua_pushinteger(L, WIDTH);
    lua_pushinteger(L, HEIGHT);
    return lua_pcall(L, 5, 0, 0) == LUA_OK;
}

void lua_export_positions(LuaRuntime *rt, World *w) {
    lua_State *L = rt->state;
    for (int i = 0; i < ACTORS; i++) {
        lua_rawgeti(L, 2, i * 4 + 1);
        lua_rawgeti(L, 2, i * 4 + 2);
        w->actors[i].x = (int)lua_tointeger(L, -2);
        w->actors[i].y = (int)lua_tointeger(L, -1);
        lua_pop(L, 2);
    }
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

int lua_arena_begin(LuaRuntime *rt, const Arena *a) {
    if (!lua_load_builtin(rt, chase, "chase")) return 0;
    lua_State *L = rt->state;
    lua_createtable(L, ENEMIES * FIELDS, 0);
    for (int i = 0; i < ENEMIES; i++)
        for (int j = 0; j < FIELDS; j++) {
            lua_pushinteger(L, a->slots[i][j]);
            lua_rawseti(L, 2, i * FIELDS + j + 1);
        }
    return 1;
}

int lua_arena_step(LuaRuntime *rt, int target) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, target);
    lua_pushinteger(L, ENEMIES);
    lua_pushinteger(L, WIDTH);
    lua_pushinteger(L, HEIGHT);
    return lua_pcall(L, 5, 0, 0) == LUA_OK;
}

void lua_arena_export(LuaRuntime *rt, Arena *a) {
    lua_State *L = rt->state;
    for (int i = 0; i < ENEMIES; i++)
        for (int j = 0; j < FIELDS; j++) {
            lua_rawgeti(L, 2, i * FIELDS + j + 1);
            a->slots[i][j] = (int)lua_tointeger(L, -1);
            lua_pop(L, 1);
        }
}
