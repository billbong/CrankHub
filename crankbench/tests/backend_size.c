// Link-only ARM probe. No launcher, benchmark timing buffers or cartridge loader.
#include "pd_api.h"
#include "bench/pursuit.h"

int eventHandler(PlaydateAPI *pd, PDSystemEvent event, uint32_t arg) {
    if (event != kEventInit) return 0;
    Pursuit p;
    if (!pursuit_begin(&p, BACKEND)) return -1;
    uint8_t *pixels = pd->graphics->getFrame();
    for (unsigned tick = 0; tick < ARENA_WARMUP + ARENA_SAMPLES; tick++) {
        // Keep dispatch constant even across calls into other translation units.
        p.backend = BACKEND;
        if (!pursue(&p, tick)) return -1;
        p.backend = BACKEND;
        sync_arena(&p);
        arena_draw(&p.arena, pixels);
        p.hash = arena_hash(p.hash, &p.arena);
    }
    if (BACKEND == AI_LUA) lua_end(&p.lua);
    return p.hash == AI_DIGEST && !p.lua.live ? 0 : -1;
}
