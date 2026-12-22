#ifndef CRANK_PURSUIT_H
#define CRANK_PURSUIT_H
#include "lua_move.h"

typedef enum { AI_C, AI_VM, AI_LUA, AI_MODES } Backend;
typedef struct { Arena arena; LuaRuntime lua; Backend backend; uint32_t hash; } Pursuit;
#define AI_DIGEST UINT32_C(0x7f24e21b)

static inline const char *ai_name(Backend backend) {
    static const char *const names[] = {"ai_c", "ai_vm", "ai_lua"};
    return names[backend];
}

static inline int pursuit_begin(Pursuit *p, Backend backend) {
    p->backend = backend;
    p->hash = UINT32_C(2166136261);
    arena_init(&p->arena);
    p->lua = (LuaRuntime){0};
    return backend != AI_LUA || lua_arena_begin(&p->lua, &p->arena);
}

static inline int pursue(Pursuit *p, unsigned tick) {
    p->arena.target = 160 + 20 * ((tick / 45) % 5);
    switch (p->backend) {
    case AI_C: arena_native(&p->arena); return 1;
    case AI_VM: return arena_vm(&p->arena);
    case AI_LUA: return lua_arena_step(&p->lua, p->arena.target);
    default: return 0;
    }
}

static inline void sync_arena(Pursuit *p) {
    if (p->backend == AI_LUA) lua_arena_export(&p->lua, &p->arena);
}
#endif
