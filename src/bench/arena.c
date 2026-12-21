#include "arena.h"
#include <string.h>

void arena_init(Arena *a) {
    for (int i = 0; i < ENEMIES; i++) {
        int *e = a->slots[i];
        e[0] = i * 43 % WIDTH;
        e[1] = i * 73 % HEIGHT;
        e[2] = i % 9;
        e[3] = 0;
    }
    a->target = 200;
}

void arena_native(Arena *a) {
    for (int i = 0; i < ENEMIES; i++) {
        int *e = a->slots[i];
        if (e[2] > 0) {
            e[2]--;
            continue;
        }
        if (e[0] < a->target) e[0]++;
        else if (e[0] > a->target) e[0]--;
        if (e[1] < 120) e[1]++;
        else if (e[1] > 120) e[1]--;
        if (e[0] == a->target && e[1] == 120) {
            e[0] = (e[0] + 173 + i) % WIDTH;
            e[1] = (e[1] + 89 + i) % HEIGHT;
            e[2] = 6 + i % 13;
            e[3]++;
        }
    }
}

// Hash the entire state trajectory outside the timed interval. No struct padding.
uint32_t arena_hash(uint32_t h, const Arena *a) {
    h = (h ^ (unsigned)a->target) * UINT32_C(16777619);
    for (int i = 0; i < ENEMIES; i++)
        for (int j = 0; j < FIELDS; j++)
            h = (h ^ (unsigned)a->slots[i][j]) * UINT32_C(16777619);
    return h;
}

static void dot(uint8_t *pixels, int x, int y) {
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT)
        pixels[y * STRIDE + x / 8] |= (uint8_t)(128u >> (x & 7));
}

void arena_draw(const Arena *a, uint8_t *pixels) {
    memset(pixels, 0, PIXELS_BYTES);
    for (int i = 0; i < ENEMIES; i++) {
        const int *e = a->slots[i];
        int x = e[0], y = e[1];
        if (e[2]) {
            dot(pixels, x, y);
            continue;
        }
        int dir = x < a->target ? -1 : 1;
        for (int d = -2; d <= 2; d++) {
            int dx = (d < 0 ? -d : d) * dir;
            dot(pixels, x + dx, y + d);
            dot(pixels, x + dx + dir, y + d);
        }
    }
    for (int i = -10; i <= 10; i++) {
        int edge = 10 - (i < 0 ? -i : i);
        dot(pixels, a->target + i, 120 - edge);
        dot(pixels, a->target + i, 120 + edge);
    }
    for (int i = -4; i <= 4; i++) {
        dot(pixels, a->target + i, 120);
        dot(pixels, a->target, 120 + i);
    }
}
