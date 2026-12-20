// Host model only. No game API, persistent records or device file operations.
#include "feed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t publisher[64]; // Full canonical public key hex accepted by feed_parse.
    char id[16];
    unsigned revision;
    uint8_t digest[64];
} Build;

typedef struct {
    Build active;
    unsigned schema, best;
} Save;

static uint8_t approved[64];

static size_t load(const char *path, uint8_t *data, size_t cap) {
    FILE *f=fopen(path,"rb");
    assert(f);
    size_t n=fread(data,1,cap,f);
    assert(!ferror(f) && fgetc(f)==EOF);
    fclose(f);
    return n;
}

static int verify(Build *out,const char *index,const char *path) {
    uint8_t wire[FEED_MAX],bytes[PACKAGE_LIMIT];
    Feed feed;
    size_t n=load(index,wire,sizeof wire);
    if (!feed_parse(&feed,wire,n) || memcmp(wire,approved,sizeof approved)) return 0;
    size_t size=load(path,bytes,sizeof bytes);
    for (int i=0;i<feed.count;i++) {
        const Listing *entry=&feed.items[i];
        Package package;
        if (!feed_check(entry,bytes,size)) continue;
        if (!package_parse(&package,bytes,size,entry->name)) return 0;
        memcpy(out->publisher,wire,sizeof out->publisher);
        strcpy(out->id,package.cover.id);
        out->revision=package.cover.revision;
        memcpy(out->digest,entry->digest,sizeof out->digest);
        return 1;
    }
    return 0;
}

static Save *lookup(Save *slots,size_t count,const Build *build) {
    if (!build) return NULL;
    for (size_t i=0;i<count;i++) {
        Build *id=&slots[i].active;
        if (!memcmp(id->publisher,build->publisher,sizeof id->publisher) &&
            !strcmp(id->id,build->id)) return &slots[i];
    }
    return NULL;
}

static const Save *visible(Save *slots,size_t count,const Build *build) {
    Save *s=lookup(slots,count,build);
    if (!s || s->schema!=1 || s->active.revision!=build->revision ||
        memcmp(s->active.digest,build->digest,sizeof build->digest)) return NULL;
    return s;
}

enum Attempt { CANCEL, SHORT_WRITE, COMMIT };

static int activate(Save *slots,size_t count,const Build *next,enum Attempt attempt) {
    Save *current=lookup(slots,count,next);
    if (!current || current->schema!=1 || current->best>999999 ||
        next->revision<=current->active.revision) return 0;
    Save staged=*current;
    staged.active=*next;
    if (attempt==CANCEL) return 0;
    // Simulate a private staging write with readback before logical publication.
    Save readback={0};
    size_t written=sizeof staged - (attempt==SHORT_WRITE);
    memcpy(&readback,&staged,written);
    if (written!=sizeof staged || memcmp(&readback,&staged,sizeof staged)) return 0;
    *current=readback;
    return 1;
}

int main(void) {
    assert(load("approved",approved,sizeof approved)==sizeof approved);
    Build v1={0},v2={0},other={0},conflict={0},unknown={0};
    assert(verify(&v1,"original/index.txt","original/beacon-1.crank"));
    assert(verify(&other,"original/index.txt","original/relay-1.crank"));
    assert(verify(&v2,"update/index.txt","update/beacon-2.crank"));
    assert(verify(&conflict,"conflict/index.txt","conflict/beacon-2.crank"));
    assert(!verify(&unknown,"different/index.txt","different/beacon-2.crank"));
    assert(!verify(&unknown,"update/index.txt","original/beacon-1.crank"));

    // Even separately approved publishers cannot share identical package saves.
    assert(load("approved-other",approved,sizeof approved)==sizeof approved);
    assert(verify(&unknown,"different/index.txt","different/beacon-2.crank"));

    Save slots[]={{v1,1,37},{other,1,200}},before[2];
    memcpy(before,slots,sizeof slots);
    assert(!visible(slots,2,NULL) && !visible(slots,2,&v2));
    assert(!activate(slots,2,&unknown,COMMIT));
    assert(!activate(slots,2,&v2,CANCEL));
    assert(!memcmp(before,slots,sizeof slots));
    assert(!activate(slots,2,&v2,SHORT_WRITE));
    assert(!memcmp(before,slots,sizeof slots));
    assert(visible(slots,2,&v1)==slots && slots[0].best==37);

    assert(activate(slots,2,&v2,COMMIT));
    assert(visible(slots,2,&v2)==slots && slots[0].best==37);
    assert(!visible(slots,2,&unknown));
    assert(!visible(slots,2,&v1) && !visible(slots,2,&conflict));
    assert(visible(slots,2,&other)==slots+1 && !memcmp(before+1,slots+1,sizeof *slots));
    memcpy(before,slots,sizeof slots);
    assert(!activate(slots,2,&v1,COMMIT) && !activate(slots,2,&conflict,COMMIT));
    assert(!memcmp(before,slots,sizeof slots));
    Save incompatible={v1,2,37};
    assert(!activate(&incompatible,1,&v2,COMMIT));
    assert(incompatible.schema==2 && incompatible.best==37 && incompatible.active.revision==1);
    puts("Host saves: Beacon 1 -> 2 kept 37, Relay kept 200, cancellation and short write preserved both");
}
