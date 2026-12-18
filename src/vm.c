#include "world.h"
#include <stddef.h>

// This fixed, trusted program benchmarks dispatch. Never feed it external bytes.
enum Op { ADD, MOD };
enum Register { X, Y, VX, VY, CRANK, W, H };
typedef struct { uint8_t op, dst, src; } Instruction;
static const Instruction move[] = {
    {ADD, X, VX}, {ADD, X, CRANK}, {ADD, X, W}, {MOD, X, W},
    {ADD, Y, VY}, {ADD, Y, H}, {MOD, Y, H}
};

// Keep the interpreter generic so the compiler cannot fold this into native_move.
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa))
#elif defined(__clang__)
__attribute__((noinline))
#endif
static void execute(const Instruction *code, size_t count, int *r) {
    for (size_t pc = 0; pc < count; pc++) {
        Instruction ins = code[pc];
        switch (ins.op) {
        case ADD: r[ins.dst] += r[ins.src]; break;
        case MOD: r[ins.dst] %= r[ins.src]; break;
        }
    }
}

void vm_move(World *world, int crank) {
    for (int i = 0; i < ACTORS; i++) {
        Body *b = &world->actors[i];
        int r[] = {b->x, b->y, b->vx, b->vy, crank, WIDTH, HEIGHT};
        execute(move, sizeof move / sizeof *move, r);
        b->x = r[X];
        b->y = r[Y];
    }
}

// A one-instruction program invokes the same native batch as C and Lua.
enum { MOVE_ALL = 1 };
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa))
#elif defined(__clang__)
__attribute__((noinline))
#endif
static int dispatch(const uint8_t *program, World *world, int crank) {
    if (*program != MOVE_ALL) return 0;
    native_move(world, crank);
    return 1;
}

int vm_batch(World *world, int crank) {
    static const uint8_t program[] = {MOVE_ALL};
    return dispatch(program, world, crank);
}
