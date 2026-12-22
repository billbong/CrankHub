#include "receipt.h"
#include <string.h>

int pd_read_data(const struct playdate_file *disk,const char *path,uint8_t *bytes,size_t cap) {
    SDFile *f=disk->open(path,kFileReadData);
    if (!f) return -1;
    size_t used=0;
    int ok=1;
    while (used<cap) {
        int n=disk->read(f,bytes+used,cap-used);
        if (n<0 || (size_t)n>cap-used) { ok=0; break; }
        if (!n) break;
        used+=n;
    }
    uint8_t extra;
    if (used==cap && disk->read(f,&extra,1)!=0) ok=0;
    return disk->close(f)==0 && ok ? (int)used : -1;
}

// One synchronous reader on the Hub update thread. Keep this storage
// independent of both the active download and the running Lua cartridge.
// No caller retains pointers into it. Reject nested reads before opening.
int pd_receipt(const struct playdate_file *disk,const char *name,Receipt *out) {
    static uint8_t wire[FEED_MAX];
    static Feed feed;
    static int busy;
    char path[sizeof("Evidence/")+NAME_BYTES]="Evidence/";
    if (busy || !package_name(name)) return -1;
    strcat(path,name);
    busy=1;
    int n=pd_read_data(disk,path,wire,sizeof wire);
    int result=-1;
    if (n>0 && feed_receipt(&feed,wire,n,name)) {
        for (int i=0;i<feed.count;i++) {
            if (strcmp(feed.items[i].name,name)) continue;
            memcpy(out->publisher,wire,sizeof out->publisher);
            out->item=feed.items[i];
            result=n;
            break;
        }
    }
    busy=0;
    return result;
}
