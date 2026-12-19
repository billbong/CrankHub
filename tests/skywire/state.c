#include <lua.h>
extern void *skywire_vm(void);
#include <string.h>

// cart.c keeps the update closure at stack index 1. Read without running Lua.
int skywire_value(const char *field,long long *out) {
    lua_State *L=skywire_vm();
    if (!L || lua_gettop(L)!=2 || !lua_isfunction(L,1)) return 0;
    for (int i=1;;i++) {
        const char *name=lua_getupvalue(L,1,i);
        if (!name) return 0;
        int match=!strcmp(name,field), valid=0;
        if (match) *out=lua_tointegerx(L,-1,&valid);
        lua_pop(L,1);
        if (match) return valid;
    }
}
