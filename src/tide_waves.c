#include "tide.h"
#include <lua.h>

// No Lua objects cross the SDK boundary. Read four integers per spawn group.
int wave_start(LuaRuntime *rt) {
    const char *source =
#include "waves.inc"
    ;
    return lua_load_builtin(rt, source, "blacktide");
}

int wave_next(LuaRuntime *rt, int wave, int time, int event, int *out) {
    lua_State *L = rt->state;
    lua_pushvalue(L, 1);
    lua_pushinteger(L, wave);
    lua_pushinteger(L, time);
    lua_pushinteger(L, event);
    if (lua_pcall(L, 3, 4, 0) != LUA_OK) return 0;
    for (int i = 0; i < 4; i++) out[i] = (int)lua_tointeger(L, i + 2);
    lua_settop(L, 1);
    return out[0] >= 1 && out[0] <= 4 && out[1] > 0 && out[1] <= 8 && out[2] > 0;
}
