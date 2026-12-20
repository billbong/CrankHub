#ifndef CRANK_LUA_MOVE_H
#define CRANK_LUA_MOVE_H
#include "arena.h"
#include <stddef.h>
typedef struct {
    void *state;
    size_t live, peak, limit;
    unsigned work;
    const uint8_t *stamp;
    int drawing,updating;
    unsigned milestone;
} LuaMove;
int lua_begin(LuaMove *rt, World *w, int batch);
int lua_advance(LuaMove *rt, int crank);
void lua_export_positions(LuaMove *rt, World *w);
int lua_batch(LuaMove *rt, int crank);
int lua_arena_begin(LuaMove *rt, const Arena *a);
int lua_arena_step(LuaMove *rt, int target);
void lua_arena_export(LuaMove *rt, Arena *a);
void lua_end(LuaMove *rt);
#endif
