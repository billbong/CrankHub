#include "save.h"
#include "crc32.h"
#include <string.h>

// Schema 1: score only. Schema 2: 12-bit unlock above the 20-bit score.
enum { SCORE_MASK=0xfffff, MAX_UNLOCK=4095 };
// All numeric fields are little endian. No native struct padding.
enum { PUB=4, ID=68, REV=84, DIGEST=88, BEST=152, CRC=156, SIZE=160 };
typedef struct {
    char path[96];
    uint8_t data[SIZE];
} Record;

static void put(uint8_t *p,uint32_t value) {
    for (int i=0;i<4;i++) p[i]=(uint8_t)(value>>(8*i));
}

static uint32_t get(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static int digit(unsigned c) { return c>='0' && c<='9'; }

static SaveResult fetch(const SaveFiles *fs,const SaveBuild *b,Record *r) {
    if (!b || !b->revision || b->revision>9999) return SAVE_ERROR;
    for (size_t i=0;i<64;i++) {
        unsigned c=b->publisher[i];
        if (!digit(c) && !(c>='a' && c<='f')) return SAVE_ERROR;
    }
    size_t n=0;
    while (n<16 && b->id[n]) {
        unsigned c=(unsigned char)b->id[n];
        if (!(c>='a' && c<='z') && !(n && digit(c))) return SAVE_ERROR;
        n++;
    }
    if (!n || n==16) return SAVE_ERROR;
    // A single canonical name per publisher/game, independent of revision.
    memcpy(r->path,"Saves/",6);
    memcpy(r->path+6,b->publisher,64);
    r->path[70]='-';
    memcpy(r->path+71,b->id,n);
    memcpy(r->path+71+n,".sav",5);

    uint8_t *p=r->data;
    SaveResult result=fs->read(r->path,p,SIZE);
    if (result!=SAVE_OK) return result;
    if (memcmp(p,"CHS",3) || (p[3]!=1 && p[3]!=2) ||
        (p[3]==1 && get(p+BEST)>999999) || get(p+CRC)!=crc32_bytes(p,CRC) ||
        memcmp(p+PUB,b->publisher,64) || memcmp(p+ID,b->id,n+1) ||
        !get(p+REV) || get(p+REV)>9999 || (get(p+BEST)&SCORE_MASK)>999999) return SAVE_ERROR;
    return SAVE_OK;
}

static int active(const Record *r,const SaveBuild *b) {
    return get(r->data+REV)==b->revision && !memcmp(r->data+DIGEST,b->digest,64);
}

SaveResult save_progress(const SaveFiles *fs,const SaveBuild *b,unsigned *best,unsigned *milestone) {
    Record r;
    SaveResult result=fetch(fs,b,&r);
    if (result!=SAVE_OK) return result;
    if (!active(&r,b)) return SAVE_ERROR;
    *best=get(r.data+BEST)&SCORE_MASK;
    *milestone=get(r.data+BEST)>>20;
    return SAVE_OK;
}

SaveResult save_load(const SaveFiles *fs,const SaveBuild *b,unsigned *best) {
    unsigned milestone;
    return save_progress(fs,b,best,&milestone);
}

static int commit(const SaveFiles *fs,Record *r,const SaveBuild *b,uint32_t packed) {
    const char *stage="Saves/pending.tmp";
    uint8_t check[SIZE],*p=r->data;
    memset(p,0,SIZE);
    memcpy(p,"CHS",3);
    p[3]=packed>SCORE_MASK ? 2 : 1;
    memcpy(p+PUB,b->publisher,64);
    memcpy(p+ID,b->id,strlen(b->id));
    put(p+REV,b->revision);
    memcpy(p+DIGEST,b->digest,64);
    put(p+BEST,packed);
    put(p+CRC,crc32_bytes(p,CRC));
    return fs->write(stage,p,SIZE) && fs->read(stage,check,SIZE)==SAVE_OK &&
           !memcmp(check,p,SIZE) && fs->replace(stage,r->path);
}

int save_checkpoint(const SaveFiles *fs,const SaveBuild *b,unsigned best,unsigned milestone,int create) {
    Record r;
    if (best>999999 || milestone>MAX_UNLOCK) return 0;
    SaveResult result=fetch(fs,b,&r);
    if (create) {
        if (result!=SAVE_MISSING) return 0;
    } else {
        if (result!=SAVE_OK || !active(&r,b)) return 0;
        uint32_t old=get(r.data+BEST);
        if (best<(old&SCORE_MASK)) return 0;
        if (milestone<(old>>20)) milestone=old>>20;
    }
    return commit(fs,&r,b,best | (uint32_t)milestone<<20);
}

int save_score(const SaveFiles *fs,const SaveBuild *b,unsigned best,int create) {
    return save_checkpoint(fs,b,best,0,create);
}

int save_advance(const SaveFiles *fs,const SaveBuild *b) {
    Record r;
    if (fetch(fs,b,&r)!=SAVE_OK || b->revision<=get(r.data+REV)) return 0;
    return commit(fs,&r,b,get(r.data+BEST));
}
