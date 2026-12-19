// Select main.c from the host build directory, not the fixture directory.
// Keep Playdate's own Lua typedefs separate from the embedded Lua headers.
#include <main.c>

void *skywire_vm(void) {
    return session.active && session.package ? session.game.lua.state : NULL;
}
