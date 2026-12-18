#ifndef HUB_CART_H
#define HUB_CART_H
#include "lua_move.h"

// Private interface for trusted, built-in source only.
int cart_open(LuaMove *rt,const char *src,size_t bytes,unsigned seed);
int moon_open(LuaMove *rt,unsigned seed);
int cart_tick(LuaMove *rt,float angle,int a,int *result,int *cue,int *score);
int cart_draw(LuaMove *rt,uint8_t *pixels);
void *lua_track(void *ud,void *ptr,size_t old,size_t size);
#endif
