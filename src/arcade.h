#ifndef HUB_ARCADE_H
#define HUB_ARCADE_H
#include "screen.h"

#include "input.h"
#include "package.h"
typedef enum { BOOT, LIBRARY, OPTIONS, LAUNCH_ERROR, MANAGE, REMOVE_ERROR } Page;
typedef enum { STAY, PLAY, BENCHMARK, DOWNLOAD, REMOVE_CART } Action;
typedef struct {
    Page page;
    int selected, count, skipped;
    Cover covers[SLOT_LIMIT];
    unsigned size[SLOT_LIMIT], total[SLOT_LIMIT], copies[SLOT_LIMIT];
    char usage[48],available[24]; // Refreshed once on entering Options.
    unsigned animation, boot;
    int offset, option, mute, still, click, tracking;
    float last_angle, turn;
} Arcade;
Action browse(Arcade *a, Input in);
void home(Arcade *a, int error);
void arcade_draw(const Arcade *a, uint8_t *pixels);
void launcher_art(uint8_t *pixels, int width);
#endif
