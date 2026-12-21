#ifndef CRANK_FEED_H
#define CRANK_FEED_H
#include "package.h"

enum { FEED_MAX=1400, WIRE_MAX=((PACKAGE_LIMIT+2)/3)*4+1 };
typedef struct {
    char name[NAME_BYTES],title[10];
    uint8_t digest[64];
    unsigned size;
} Listing;
typedef struct {
    Listing items[SLOT_LIMIT];
    int count;
} Feed;

#define LAN_INDEX "dev-1.txt"
#define FEED_INDEX "live.txt"
int feed_github(Feed *out,const uint8_t *wire,size_t size);
int feed_evidence(Feed *out,const uint8_t *wire,size_t size);
int feed_parse(Feed *out,const uint8_t *wire,size_t size);
int feed_unpack(const Listing *entry,uint8_t *wire,size_t length);
int feed_check(const Listing *entry,const uint8_t *data,size_t length);
#endif
