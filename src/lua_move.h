#ifndef CRANK_LUA_MOVE_H
#define CRANK_LUA_MOVE_H
#include "world.h"
#include <stddef.h>
typedef struct {
    void *state;
    size_t live, peak;
} LuaMove;
int lua_begin(LuaMove *rt, const World *w);
int lua_move(LuaMove *rt, World *w, int crank);
void lua_end(LuaMove *rt);
#endif
