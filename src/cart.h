#ifndef HUB_CART_H
#define HUB_CART_H
#include "lua_move.h"

#include "package.h"

enum { CART_HEAP=65536, CART_STEPS=25000, CART_WORK=300000 };
int cart_package(LuaMove *rt,const Package *p,unsigned seed);
int cart_open(LuaMove *rt,const char *src,size_t bytes,unsigned seed);
int moon_open(LuaMove *rt,unsigned seed);
int cart_tick(LuaMove *rt,float angle,int a,int dx,int dy,int *result,int *cue,int *score);
int cart_draw(LuaMove *rt,uint8_t *pixels);
void *lua_track(void *ud,void *ptr,size_t old,size_t size);
#endif
