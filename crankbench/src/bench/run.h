#ifndef CRANK_RUN_H
#define CRANK_RUN_H
#include "lua_move.h"

typedef enum { NATIVE, VM, LUA54, VM_BATCH, LUA_BATCH, LUA_EXPORT, MODES } Mode;
typedef struct { World world; LuaRuntime lua; Mode mode; } Run;

static inline const char *name(Mode mode) {
    static const char *const names[MODES] = {
        "native", "vm", "lua54", "vm_batch", "lua_batch", "lua_export"
    };
    return names[mode];
}

static inline int begin(Run *r, Mode mode) {
    r->mode = mode;
    reset_world(&r->world);
    r->lua = (LuaRuntime){0};
    switch (mode) {
    case LUA54: case LUA_EXPORT: return lua_begin(&r->lua, &r->world, 0);
    case LUA_BATCH: return lua_begin(&r->lua, &r->world, 1);
    default: return mode < MODES;
    }
}

// For the transfer-only case, update Lua's table outside the measured interval.
static inline int prepare(Run *r, unsigned tick) {
    return r->mode != LUA_EXPORT || lua_advance(&r->lua, crank_delta(tick));
}

static inline int step(Run *r, unsigned tick) {
    if (r->mode == LUA_EXPORT) {
        lua_export_positions(&r->lua, &r->world);
        return 1;
    }
    int crank = crank_delta(tick);
    switch (r->mode) {
    case NATIVE: native_move(&r->world, crank); return 1;
    case VM: vm_move(&r->world, crank); return 1;
    case LUA54:
        if (!lua_advance(&r->lua, crank)) return 0;
        lua_export_positions(&r->lua, &r->world);
        return 1;
    case VM_BATCH: return vm_batch(&r->world, crank);
    case LUA_BATCH: return lua_batch(&r->lua, crank);
    default: return 0;
    }
}
#endif
