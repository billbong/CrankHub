#ifndef CRANK_TIDE_H
#define CRANK_TIDE_H
#include "lua_move.h"

enum { FISH = 64, ROUNDS = 100, FOAM = 80, WAVE_TICKS = 1000, HULL = 6 };
typedef enum { SAIL, REFIT, LOST, WON } Scene;
typedef enum { SILENT, FIRE, SINK, REPAIR, BURST, HURT, CHIME } Cue;
typedef struct { float x,y; } Point;
typedef struct {
    Point pos, vel;
    int type, hp, age, flash;
} Fish;
typedef struct { Point pos, vel; int life, hostile; } Round;
typedef struct { Point pos, vel; int life; } Fleck;
typedef struct {
    LuaMove script;
    Scene scene;
    Cue cue;
    unsigned seed;
    unsigned avg_fps, low_fps, max_ms;
    int wave, age, tick, spawn, event, health, reload, grace, charge, pulse;
    int score, kills, combo, chain, rapid, spread, boss_hp, damage;
    Point player, aim;
    Fish fish[FISH];
    Round rounds[ROUNDS];
    Fleck foam[FOAM];
    unsigned next_foam;
} Tide;

int tide_start(Tide *g, unsigned seed);
void tide_stop(Tide *g);
void tide_tick(Tide *g, int dx, int dy, float angle);
void tide_refit(Tide *g, int right);
void tide_draw(const Tide *g, uint8_t *pixels, int docked);
void tide_title(uint8_t *pixels, unsigned time);
int wave_start(LuaMove *rt);
int wave_next(LuaMove *rt, int wave, int time, int event, int *out);
#endif
