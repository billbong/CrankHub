#include <lua.h>
#include "lua_move.h"
#include <stdlib.h>

// One protected call per frame. Slots 1 and 2 hold the function and flat table.
static const char program[] =
    "local t, crank, n, w, h = ...\n"
    "for i = 1, n*4, 4 do\n"
    "  t[i] = (t[i] + t[i+2] + crank + w) % w\n"
    "  t[i+1] = (t[i+1] + t[i+3] + h) % h\n"
    "end";

static const char *reader(lua_State *L, void *ud, size_t *len) {
    (void)L;
    int *done = ud;
    if (*done) { *len = 0; return NULL; }
    *done = 1;
    *len = sizeof program - 1;
    return program;
}

static void *track(void *ud, void *ptr, size_t old, size_t size) {
    LuaMove *rt = ud;
    if (!ptr) old = 0; // Lua passes a type tag for new objects.
    if (!size) {
        free(ptr);
        rt->live -= old;
        return NULL;
    }
    void *next = realloc(ptr, size);
    if (next) {
        rt->live = rt->live - old + size;
        if (rt->live > rt->peak) rt->peak = rt->live;
    }
    return next;
}

int lua_begin(LuaMove *rt, const World *w) {
    *rt = (LuaMove){0};
    lua_State *L = rt->state = lua_newstate(track, rt);
    int done = 0;
    if (!L || lua_load(L, reader, &done, "move", "t") != LUA_OK) return 0;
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

int lua_move(LuaMove *rt, World *w, int crank) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 2);
    lua_pushinteger(L, crank);
    lua_pushinteger(L, ACTORS);
    lua_pushinteger(L, WIDTH);
    lua_pushinteger(L, HEIGHT);
    if (lua_pcall(L, 5, 0, 0) != LUA_OK) return 0;
    for (int i = 0; i < ACTORS; i++) {
        lua_rawgeti(L, 2, i * 4 + 1);
        lua_rawgeti(L, 2, i * 4 + 2);
        w->actors[i].x = (int)lua_tointeger(L, -2);
        w->actors[i].y = (int)lua_tointeger(L, -1);
        lua_pop(L, 2);
    }
    return 1;
}

void lua_end(LuaMove *rt) {
    if (rt->state) lua_close(rt->state);
    rt->state = NULL;
}
