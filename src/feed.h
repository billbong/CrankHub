#ifndef CRANK_FEED_H
#define CRANK_FEED_H
#include "package.h"

enum { FEED_LIMIT=20, FEED_MAX=13312, WIRE_MAX=((PACKAGE_LIMIT+2)/3)*4+1 };
typedef struct {
    char name[NAME_BYTES],title[10];
    uint8_t digest[64];
    unsigned size,runtime;
    char ref[41]; // Empty for the catalog tip, otherwise a full Git commit ID.
} Listing;
typedef struct {
    Listing items[FEED_LIMIT];
    int count;
} Feed;

#define LAN_INDEX "dev-1.txt"
#define FEED_INDEX "runtime.txt"
int feed_github(Feed *out,const uint8_t *wire,size_t size);
int feed_receipt(Feed *out,const uint8_t *wire,size_t size,const char *name);
int feed_evidence(Feed *out,const uint8_t *wire,size_t size);
int feed_parse(Feed *out,const uint8_t *wire,size_t size);
int feed_unpack(const Listing *entry,uint8_t *wire,size_t length);
int feed_check(const Listing *entry,const uint8_t *data,size_t length);
#endif
