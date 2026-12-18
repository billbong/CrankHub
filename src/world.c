#include "world.h"
#include <string.h>

void reset_world(World *w) {
    memset(w, 0, sizeof *w);
    for (int i = 0; i < ACTORS; i++) {
        w->actors[i] = (Body){(i * 43) % WIDTH, (i * 73) % HEIGHT,
                              i % 7 - 3, (i * 3) % 5 - 2};
    }
}

int crank_delta(unsigned tick) {
    return (int)((tick * 17u + tick / 7u) % 9u) - 4;
}

void native_move(World *w, int crank) {
    for (int i = 0; i < ACTORS; i++) {
        Body *b = &w->actors[i];
        b->x = (b->x + b->vx + crank + WIDTH) % WIDTH;
        b->y = (b->y + b->vy + HEIGHT) % HEIGHT;
    }
}

static void pixel(uint8_t *pixels, int x, int y) {
    pixels[y * STRIDE + x / 8] |= (uint8_t)(0x80u >> (x & 7));
}

void finish_frame(World *w, uint8_t *pixels) {
    memset(pixels, 0, PIXELS_BYTES);
    for (int i = 0; i < ACTORS; i++) {
        const Body *b = &w->actors[i];
        int dx = b->x - WIDTH / 2, dy = b->y - HEIGHT / 2;
        if (dx * dx + dy * dy <= 30 * 30) {
            w->hits++;
            w->sparks[w->emitted++ % SPARKS] = (Body){b->x, b->y, i % 9 - 4, -5};
        }
        // A clipped five-pixel sprite.
        pixel(pixels, b->x, b->y);
        if (b->x) pixel(pixels, b->x - 1, b->y);
        if (b->y) pixel(pixels, b->x, b->y - 1);
        if (b->x + 1 < WIDTH) pixel(pixels, b->x + 1, b->y);
        if (b->y + 1 < HEIGHT) pixel(pixels, b->x, b->y + 1);
    }
    for (int i = 0; i < SPARKS; i++) {
        Body *s = &w->sparks[i];
        if (s->vy == 0) continue;
        s->x = (s->x + s->vx + WIDTH) % WIDTH;
        s->y = (s->y + s->vy + HEIGHT) % HEIGHT;
        pixel(pixels, s->x, s->y);
        s->vy++;
    }
}

static uint32_t mix(uint32_t h, uint32_t value) {
    return (h ^ value) * UINT32_C(16777619);
}

uint32_t digest(const World *w, const uint8_t *pixels) {
    uint32_t h = mix(mix(UINT32_C(2166136261), w->hits), w->emitted);
    for (int i = 0; i < ACTORS + SPARKS; i++) {
        const Body *b = i < ACTORS ? &w->actors[i] : &w->sparks[i - ACTORS];
        h = mix(mix(mix(mix(h, b->x), b->y), b->vx), b->vy);
    }
    for (int i = 0; i < PIXELS_BYTES; i++) h = mix(h, pixels[i]);
    return h;
}
