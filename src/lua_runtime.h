#ifndef CRANK_LUA_RUNTIME_H
#define CRANK_LUA_RUNTIME_H
#include <stdint.h>
#include <stddef.h>
#include "game_memory.h"
typedef struct {
    void *state;
    size_t live, peak, limit;
    unsigned work;
    uint32_t ticks;
    const uint8_t *stamp;
    int drawing,updating;
    unsigned milestone;
    GameMemory memory;
    Migration migration;
} LuaRuntime;

void *lua_track(void *ud,void *ptr,size_t old,size_t size);
void lua_end(LuaRuntime *rt);
// For trusted, NUL-terminated built-in scripts. Cartridges use cart_open.
int lua_load_builtin(LuaRuntime *rt, const char *source, const char *name);
#endif
