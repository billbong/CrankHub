#ifndef CRANK_LUA_MOVE_H
#define CRANK_LUA_MOVE_H
#include "arena.h"
#include "lua_runtime.h"
int lua_begin(LuaRuntime *rt, World *w, int batch);
int lua_advance(LuaRuntime *rt, int crank);
void lua_export_positions(LuaRuntime *rt, World *w);
int lua_batch(LuaRuntime *rt, int crank);
int lua_arena_begin(LuaRuntime *rt, const Arena *a);
int lua_arena_step(LuaRuntime *rt, int target);
void lua_arena_export(LuaRuntime *rt, Arena *a);
#endif
