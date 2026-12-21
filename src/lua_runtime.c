#include "lua_runtime.h"
#include <lua.h>
#include <stdlib.h>
#include <string.h>

void *lua_track(void *ud, void *ptr, size_t old, size_t size) {
    LuaRuntime *rt = ud;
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

void lua_end(LuaRuntime *rt) {
    if (rt->state) lua_close(rt->state);
    rt->state = NULL;
}

static const char *reader(lua_State *L, void *ud, size_t *len) {
    (void)L;
    const char **source = ud;
    const char *chunk = *source;
    *len = chunk ? strlen(chunk) : 0;
    *source = NULL;
    return chunk;
}

int lua_load_builtin(LuaRuntime *rt, const char *source, const char *name) {
    *rt = (LuaRuntime){0};
    lua_State *L = rt->state = lua_newstate(lua_track, rt);
    return L && lua_load(L, reader, &source, name, "t") == LUA_OK;
}
