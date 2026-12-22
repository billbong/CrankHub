#ifndef HUB_CART_H
#define HUB_CART_H
#include "lua_runtime.h"

#include "package.h"

enum { CART_HEAP=65536, CART_STEPS=25000, CART_WORK=300000 };
enum { CART_SPRITE_PIXELS=16384, CART_CONTACTS=256 };
int cart_package(LuaRuntime *rt,const Package *p,unsigned seed);
int cart_open(LuaRuntime *rt,const char *src,size_t bytes,unsigned seed);
int moon_open(LuaRuntime *rt,unsigned seed);
int cart_tick(LuaRuntime *rt,float angle,int a,int dx,int dy,int *result,int *cue,int *score);
int cart_draw(LuaRuntime *rt,uint8_t *pixels);
#endif
