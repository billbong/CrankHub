#ifndef HUB_INK_H
#define HUB_INK_H
#include "screen.h"
void canvas(uint8_t *pixels, int white);
typedef struct { uint16_t mask, white; } InkRow;
void blit(int x,int y,const InkRow *rows,int height);
void dot(int x, int y, int on);
void box(int x, int y, int w, int h, int on);
void line(int x, int y, int u, int v, int on);
void ring(int x, int y, int r, int on);
void disc(int x, int y, int r, int on);
void text(int x, int y, const char *s, int scale, int on);
void centered(int y, const char *s, int scale, int on);
void number(int x, int y, int value, int width, int scale, int on);
void logo_text(int x,int y,const char *s,int scale,int white);
#endif
