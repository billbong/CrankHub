#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <unistd.h>
#include "save.h"
#include "feed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef SaveBuild Build;

typedef struct {
    Build active;
    unsigned schema, best;
} Save;

static uint8_t approved[64];

static size_t load(const char *path, uint8_t *data, size_t cap) {
    FILE *f=fopen(path,"rb");
    if (!f) return 0;
    size_t n=fread(data,1,cap,f);
    if (fgetc(f)!=EOF || ferror(f)) n=0;
    fclose(f);
    return n;
}

static void retain(const char *dir,const char *name,const uint8_t *data,size_t size) {
    char path[96];
    int n=snprintf(path,sizeof path,"%s/%s",dir,name);
    assert(n>0 && (size_t)n<sizeof path);
    FILE *f=fopen(path,"wbx");
    assert(f && fwrite(data,1,size,f)==size);
    assert(!fclose(f));
}

// Test-only installation captures exactly the bytes accepted by the verifier.
static int check_build(Build *out,const char *index,const char *path,int install) {
    uint8_t wire[FEED_MAX],bytes[PACKAGE_LIMIT];
    Feed feed;
    size_t n=load(index,wire,sizeof wire);
    if (!feed_parse(&feed,wire,n) || memcmp(wire,approved,sizeof approved)) return 0;
    size_t size=load(path,bytes,sizeof bytes);
    for (int i=0;i<feed.count;i++) {
        const Listing *entry=&feed.items[i];
        Package package;
        const char *base=strrchr(path,'/');
        if (strcmp(entry->name,base ? base+1 : path) || !feed_check(entry,bytes,size)) continue;
        if (!package_parse(&package,bytes,size,entry->name)) return 0;
        if (install) {
            retain("device/Cartridges",entry->name,bytes,size);
            retain("device/Evidence",entry->name,wire,n);
        }
        memcpy(out->publisher,wire,sizeof out->publisher);
        strcpy(out->id,package.cover.id);
        out->revision=package.cover.revision;
        memcpy(out->digest,entry->digest,sizeof out->digest);
        return 1;
    }
    return 0;
}

static int verify(Build *out,const char *index,const char *path) {
    return check_build(out,index,path,0);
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

static int shorten,interrupt;
#ifdef TEST_PD_SAVE
#include "../sdk/save_pd_mock.h"
#endif

static int reopen(Build *out,const char *name) {
#ifdef TEST_PD_SAVE
    char path[96];
    uint8_t bytes[PACKAGE_LIMIT];
    snprintf(path,sizeof path,"Cartridges/%s",name);
    size_t n=load(path,bytes,sizeof bytes);
    return load("approved",approved,sizeof approved)==sizeof approved &&
           pd_save_identity(out,approved,name,bytes,n);
#else
    char proof[96],game[96];
    snprintf(proof,sizeof proof,"Evidence/%s",name);
    snprintf(game,sizeof game,"Cartridges/%s",name);
    return load("approved",approved,sizeof approved)==sizeof approved &&
           verify(out,proof,game);
#endif
}

static void offline(int allowed) {
    Build old,other,next;
    assert(reopen(&old,"beacon-1.crank"));
    assert(reopen(&other,"relay-4.crank"));
    Save slots[]={{old,1,37},{other,1,200}};
    assert(visible(slots,2,&old)==slots && visible(slots,2,&other)==slots+1);
    const Build *candidate=reopen(&next,"beacon-2.crank") ? &next : NULL;
    if (allowed) {
        assert(candidate && lookup(slots,2,candidate)==slots);
        assert(activate(slots,2,candidate,COMMIT));
        assert(!visible(slots,2,&old) && visible(slots,2,candidate)==slots);
    } else {
        assert(!candidate && !visible(slots,2,candidate));
        assert(!activate(slots,2,candidate,COMMIT));
        assert(visible(slots,2,&old)==slots);
    }
    assert(slots[0].best==37 && visible(slots,2,&other)==slots+1 && slots[1].best==200);
}

#ifndef TEST_PD_SAVE
// POSIX adapter for disposable host storage only.
static SaveResult read_record(const char *path,uint8_t *bytes,size_t size) {
    FILE *f=fopen(path,"rb");
    if (!f) return errno==ENOENT ? SAVE_MISSING : SAVE_ERROR;
    int exact=fread(bytes,1,size,f)==size && fgetc(f)==EOF && !ferror(f);
    return fclose(f)==0 && exact ? SAVE_OK : SAVE_ERROR;
}


static int stage_record(const char *path,const uint8_t *bytes,size_t size) {
    FILE *f=fopen(path,"wb");
    if (!f) return 0;
    size_t n=fwrite(bytes,1,size-shorten,f);
    int ok=fflush(f)==0 && fsync(fileno(f))==0;
    return fclose(f)==0 && ok && n==size;
}

static int replace_record(const char *stage,const char *path) {
    if (interrupt && !--interrupt) _exit(42);
    return rename(stage,path)==0;
}

static int prior(const Build *current,unsigned revision,const uint8_t *digest) {
    char name[NAME_BYTES];
    Build old;
    snprintf(name,sizeof name,"%s-%u.crank",current->id,revision);
    return reopen(&old,name) && !memcmp(old.publisher,current->publisher,64) &&
           !memcmp(old.digest,digest,64);
}

static const SaveFiles files={read_record,stage_record,replace_record,prior,NULL};
#else
static SaveFiles files;
#endif

static void persistent(const char *mode) {
    Build old={0},next={0},other={0};
    unsigned best=0;
    assert(reopen(&old,"beacon-1.crank") && reopen(&other,"relay-4.crank"));
    if (!strcmp(mode,"--seed")) {
        assert(save_score(&files,&old,12,1) && save_score(&files,&old,37,0));
        assert(save_score(&files,&other,200,1));
        return;
    }
    assert(save_load(&files,&other,&best)==SAVE_OK && best==200);
    if (!strcmp(mode,"--bad-record")) {
        assert(save_load(&files,&old,&best)==SAVE_ERROR);
        assert(!save_score(&files,&old,0,1));
        return;
    }
#ifdef TEST_PD_SAVE
    if (!strcmp(mode,"--no-proof")) {
        assert(!reopen(&next,"beacon-2.crank") && !save_advance(&files,&next));
        assert(save_load(&files,&old,&best)==SAVE_OK && best==37);
        return;
    }
    if (!strcmp(mode,"--io-errors")) {
        fail_stat=1;
        assert(!save_score(&files,&old,0,1));
        fail_stat=0;
        fail_flush=1;
        assert(!save_score(&files,&old,100,0));
        fail_flush=0;
        fail_rename=1;
        assert(!save_score(&files,&old,100,0));
        return;
    }
#endif
    assert(reopen(&next,"beacon-2.crank"));
    if (!strcmp(mode,"--recover") || !strcmp(mode,"--stop-backup") || !strcmp(mode,"--stop-reset")) {
        unsigned unlocked=99;
        assert(save_activate(&files,&old,&best,&unlocked)==SAVE_ERROR);
        interrupt=!strcmp(mode,"--stop-backup") ? 1 : !strcmp(mode,"--stop-reset") ? 2 : 0;
        assert(save_activate(&files,&next,&best,&unlocked)==SAVE_RECOVERED);
        assert(!best && !unlocked);
        assert(save_progress(&files,&next,&best,&unlocked)==SAVE_OK && !best && !unlocked);
        return;
    }
    if (!strcmp(mode,"--bounds")) {
        unsigned unlocked=0;
        assert(!save_checkpoint(&files,&next,37,4096,0));
        assert(save_checkpoint(&files,&next,37,4095,0));
        assert(save_score(&files,&next,999999,0));
        assert(save_progress(&files,&next,&best,&unlocked)==SAVE_OK);
        assert(best==999999 && unlocked==4095);
        return;
    }
    if (!strcmp(mode,"--reloaded")) {
        assert(save_load(&files,&next,&best)==SAVE_OK && best==37);
        assert(save_load(&files,&old,&best)==SAVE_ERROR);
        assert(!save_score(&files,&old,99,0) && !save_advance(&files,&old));
        return;
    }
    assert(save_load(&files,&old,&best)==SAVE_OK && best==37);
    assert(save_load(&files,&next,&best)==SAVE_ERROR);
    assert(!save_score(&files,&next,0,1));
    shorten=!strcmp(mode,"--short");
    interrupt=!strcmp(mode,"--interrupt");
    assert(shorten || interrupt || !strcmp(mode,"--advance"));
    assert(save_advance(&files,&next)==!shorten);
}

int main(int argc,char **argv) {
    if (argc==2) {
#ifdef TEST_PD_SAVE
        const SaveFiles *adapter=pd_save_files(&mock);
        assert(adapter);
        files=*adapter;
#endif
        if (!strcmp(argv[1],"--offline") || !strcmp(argv[1],"--denied"))
            offline(!strcmp(argv[1],"--offline"));
        else persistent(argv[1]);
        return 0;
    }
    assert(argc==1);
    assert(load("approved",approved,sizeof approved)==sizeof approved);
    Build v1={0},v2={0},other={0},conflict={0},unknown={0};
    assert(check_build(&v1,"original/index.txt","original/beacon-1.crank",1));
    assert(check_build(&other,"original/index.txt","original/relay-4.crank",1));
    assert(check_build(&v2,"update/index.txt","update/beacon-2.crank",1));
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
