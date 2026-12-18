#ifndef HUB_INPUT_H
#define HUB_INPUT_H
typedef enum { BLACKTIDE, MOONSHIFT, GAME_COUNT } GameId;
typedef struct {
    unsigned ms;
    float angle;
    int docked, dx, dy, horizontal, vertical, a, b;
} Input;
#endif
