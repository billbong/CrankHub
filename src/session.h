#ifndef HUB_SESSION_H
#define HUB_SESSION_H
#include "input.h"
#include "package.h"
#include "tide.h"

typedef struct {
    unsigned last, pending, frames, elapsed, window_ms, window_count;
    unsigned avg_fps, low_fps, max_ms;
    int running;
} FrameClock;

typedef struct {
    GameId id;
    const Package *package;
    int active, score, pressed;
    Scene phase;
    unsigned scene_ms;
    FrameClock clock;
    union { Tide tide; LuaRuntime lua; } game;
} Session;

int session_start(Session *s, GameId id, unsigned seed);
int session_package(Session *s,const Package *p,unsigned seed);
int session_frame(Session *s, Input in, uint8_t *pixels, Cue *sound);
int session_close(Session *s);
void session_resume(Session *s);
#endif
