#ifndef CRANK_ARENA_H
#define CRANK_ARENA_H
#include "world.h"

enum { ENEMIES = 64, FIELDS = 4, ARENA_WARMUP = 60, ARENA_SAMPLES = 600 };
typedef struct {
    int slots[ENEMIES][FIELDS]; // x, y, respawn delay, spawn count
    int target;
} Arena;

void arena_init(Arena *a);
void arena_native(Arena *a);
int arena_vm(Arena *a);
void arena_draw(const Arena *a, uint8_t *pixels);
uint32_t arena_hash(uint32_t previous, const Arena *a);
#endif
