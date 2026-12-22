#ifndef HUB_ARCADE_H
#define HUB_ARCADE_H
#include "screen.h"

#include "input.h"
#include "package.h"
typedef enum { BOOT, LIBRARY, SOURCES, OPTIONS, LAUNCH_ERROR, GAMES, DETAILS, CONFIRM_REMOVE, REMOVE_ERROR } Page;
typedef enum { STAY, PLAY, INSPECT, DOWNLOAD, REMOVE_CART } Action;
typedef struct {
    Page page;
    int selected, count, skipped;
    Cover covers[SLOT_LIMIT];
    unsigned size[SLOT_LIMIT], total[SLOT_LIMIT], copies[SLOT_LIMIT];
    char usage[56],available[24]; // Refreshed once on entering Options.
    char save[32],record[48];
    int cursor;
    unsigned animation, boot;
    int offset, option, mute, still, click, tracking;
    float last_angle, turn;
} Arcade;
Action browse(Arcade *a, Input in);
void home(Arcade *a, int error);
void arcade_draw(const Arcade *a, uint8_t *pixels);
void launcher_art(uint8_t *pixels, int width);
#endif
