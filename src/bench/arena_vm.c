#include "arena.h"
#include <stddef.h>

// Trusted, fixed bytecode. The interpreter owns the loop and all decisions.
// Each row has an opcode and up to three operands. Branch targets name labels.
enum { LOAD, STORE, INC, SET, ADD, MOD, JUMP, LT, NE, HALT };
enum { I, X, Y, DELAY, COUNT, TX, TY, ZERO, LIMIT, REGISTERS };
enum { TOP = 0, WAIT = 3, CHASE = 5, EAST = 9, WEST = 11, VERTICAL = 12,
       SOUTH = 16, NORTH = 18, CONTACT = 19, SAVE = 33, NEXT = 35 };
typedef struct { uint8_t op, a; int16_t b; uint8_t c; } Op;
static const Op code[] = {
    [TOP] = {LOAD, DELAY, 2, 0},
    {LT, ZERO, DELAY, WAIT}, {JUMP, CHASE, 0, 0},
    [WAIT] = {INC, DELAY, -1, 0}, {JUMP, NEXT, 0, 0},
    [CHASE] = {LOAD, X, 0, 0},
    {LT, TX, X, WEST}, {LT, X, TX, EAST}, {JUMP, VERTICAL, 0, 0},
    [EAST] = {INC, X, 1, 0}, {JUMP, VERTICAL, 0, 0},
    [WEST] = {INC, X, -1, 0},
    [VERTICAL] = {LOAD, Y, 1, 0},
    {LT, TY, Y, NORTH}, {LT, Y, TY, SOUTH}, {JUMP, CONTACT, 0, 0},
    [SOUTH] = {INC, Y, 1, 0}, {JUMP, CONTACT, 0, 0},
    [NORTH] = {INC, Y, -1, 0},
    [CONTACT] = {NE, X, TX, SAVE}, {NE, Y, TY, SAVE},
    {ADD, X, I, 0}, {INC, X, 173, 0}, {MOD, X, WIDTH, 0},
    {ADD, Y, I, 0}, {INC, Y, 89, 0}, {MOD, Y, HEIGHT, 0},
    {SET, DELAY, I, 0}, {MOD, DELAY, 13, 0}, {INC, DELAY, 6, 0},
    {LOAD, COUNT, 3, 0}, {INC, COUNT, 1, 0}, {STORE, COUNT, 3, 0},
    [SAVE] = {STORE, X, 0, 0}, {STORE, Y, 1, 0},
    [NEXT] = {STORE, DELAY, 2, 0}, {INC, I, 1, 0},
    {LT, I, LIMIT, TOP}, {HALT, 0, 0, 0}
};

int arena_vm(Arena *a) {
    int r[REGISTERS] = {[TX]=a->target, [TY]=120, [LIMIT]=ENEMIES};
    size_t pc = TOP;
    for (int budget = ENEMIES * 48; budget > 0 && pc < sizeof code / sizeof *code; budget--) {
        Op op = code[pc++];
        switch (op.op) {
        case LOAD: r[op.a] = a->slots[r[I]][op.b]; break;
        case STORE: a->slots[r[I]][op.b] = r[op.a]; break;
        case INC: r[op.a] += op.b; break;
        case SET: r[op.a] = r[op.b]; break;
        case ADD: r[op.a] += r[op.b]; break;
        case MOD: r[op.a] %= op.b; break;
        case JUMP: pc = op.a; break;
        case LT: if (r[op.a] < r[op.b]) pc = op.c; break;
        case NE: if (r[op.a] != r[op.b]) pc = op.c; break;
        case HALT: return 1;
        default: return 0;
        }
    }
    return 0;
}
