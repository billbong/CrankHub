#ifndef CRANK_SCREEN_H
#define CRANK_SCREEN_H
#include <stdint.h>

// Playdate rows include two bytes of padding.
enum { WIDTH = 400, HEIGHT = 240, STRIDE = 52, PIXELS_BYTES = STRIDE * HEIGHT };
#endif
