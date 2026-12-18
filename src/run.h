#ifndef CRANK_RUN_H
#define CRANK_RUN_H
#include "lua_move.h"
typedef enum { NATIVE, VM, LUA54, MODES } Mode;
typedef struct { World world; LuaMove lua; Mode mode; } Run;

static inline const char *name(Mode mode) {
    return mode == NATIVE ? "native" : mode == VM ? "vm" : "lua54";
}

static inline int begin(Run *r, Mode mode) {
    r->mode = mode;
    reset_world(&r->world);
    r->lua = (LuaMove){0};
    return mode != LUA54 || lua_begin(&r->lua, &r->world);
}

static inline int step(Run *r, unsigned tick) {
    int crank = crank_delta(tick);
    switch (r->mode) {
    case NATIVE: native_move(&r->world, crank); return 1;
    case VM: vm_move(&r->world, crank); return 1;
    case LUA54: return lua_move(&r->lua, &r->world, crank);
    default: return 0;
    }
}
#endif
