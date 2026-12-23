#ifndef CRANK_GAME_MEMORY_H
#define CRANK_GAME_MEMORY_H
#include <stdint.h>

enum { GAME_WORDS=64 };
typedef struct {
    unsigned version;
    int32_t words[GAME_WORDS];
} GameMemory;
// A bounded projection from one older layout. Unmapped words start at zero.
typedef struct {
    unsigned from,count;
    struct { int32_t low,high; uint8_t source; } fields[GAME_WORDS];
} Migration;
#endif
