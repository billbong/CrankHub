#ifndef CRANK_WORLD_H
#define CRANK_WORLD_H
#include <stdint.h>

enum {
    WIDTH = 400, HEIGHT = 240, STRIDE = 52, PIXELS_BYTES = STRIDE * HEIGHT,
    ACTORS = 200, SPARKS = 64, WARMUP = 120, SAMPLES = 1200
};

typedef struct { int x, y, vx, vy; } Body;
typedef struct {
    Body actors[ACTORS], sparks[SPARKS];
    unsigned hits, emitted;
} World;

void reset_world(World *world);
int crank_delta(unsigned tick);
void native_move(World *world, int crank);
void vm_move(World *world, int crank);
int vm_batch(World *world, int crank);
void finish_frame(World *world, uint8_t *pixels);
uint32_t digest(const World *world, const uint8_t *pixels);
#endif
