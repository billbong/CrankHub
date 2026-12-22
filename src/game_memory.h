#ifndef CRANK_GAME_MEMORY_H
#define CRANK_GAME_MEMORY_H
#include <stdint.h>

enum { GAME_WORDS=64 };
typedef struct {
    unsigned version;
    int32_t words[GAME_WORDS];
} GameMemory;
#endif
