// Single-writer filesystem that never replaces an existing destination.
#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { char path[110]; size_t size; uint8_t data[424]; } File;
static File disk[12];
static int leave_undo,reject,shorten,deny_backup,unstable,missing_proof;

static File *find(const char *path) {
    for (unsigned i=0;i<sizeof disk/sizeof *disk;i++)
        if (!strcmp(path,disk[i].path)) return &disk[i];
    return NULL;
}

static SaveResult read_file(const char *path,uint8_t *p,size_t size) {
    File *f=find(path);
    if (!f) return SAVE_MISSING;
    if (size!=f->size) return SAVE_ERROR;
    memcpy(p,f->data,size);
    if (unstable && strstr(path,".sav.a")) { p[168]^=1; unstable=0; }
    return SAVE_OK;
}

static int write_file(const char *path,const uint8_t *p,size_t size) {
    assert(!strcmp(path,"Saves/pending.tmp"));
    File *f=find(path);
    if (!f) f=find("");
    assert(f && size<=sizeof f->data);
    strcpy(f->path,path);
    f->size=size-shorten;
    memcpy(f->data,p,f->size);
    return 1; // Force the readback to detect a short write.
}

static int publish(const char *from,const char *to) {
    File *f=find(from);
    assert(f && strlen(to)<sizeof f->path);
    if (find(to)) return 0;
    if (reject || (deny_backup && strstr(to,".bak"))) return 0;
    strcpy(f->path,to);
    return 1;
}

static int retire(const char *path) {
    File *f=find(path);
    assert(f && !strstr(path,".bak"));
    if (leave_undo && strstr(path,".undo")) return 0;
    f->path[0]=0;
    return 1;
}

static int prior(const SaveBuild *b,unsigned revision,const uint8_t *digest) {
    return !missing_proof && revision<b->revision && digest[0]==revision;
}

int main(void) {
    SaveFiles fs={read_file,write_file,publish,prior,retire};
    SaveBuild b={.id="sample",.revision=1,.digest={1}};
    memset(b.publisher,'c',64);
    SaveState state,old;
    SaveInfo info;
    assert(state_open(&fs,&b,0,&state)==SAVE_ERROR);
    assert(state_open(&fs,&b,1,&state)==SAVE_MISSING);
    state.memory.words[0]=INT32_MIN;
    state.memory.words[63]=INT32_MAX;
    for (unsigned i=1;i<=40;i++) {
        state.best=i*10;
        state.milestone=i;
        state.memory.words[3]=-(int)i;
        old=state;
        assert(state_store(&fs,&b,&state));
        assert(!state_store(&fs,&b,&old));
        assert(state_open(&fs,&b,1,&state)==SAVE_OK);
        assert(state.generation==i && state.best==10*i && state.milestone==i);
        assert(state.memory.words[0]==INT32_MIN && state.memory.words[63]==INT32_MAX);
        assert(state.memory.words[3]==-(int)i);
    }
    unsigned best,unlock;
    assert(save_activate(&fs,&b,&best,&unlock)==SAVE_ERROR);
    unstable=1;
    assert(state_open(&fs,&b,1,&old)==SAVE_ERROR);
    shorten=1;
    assert(!state_store(&fs,&b,&state));
    shorten=0;
    reject=1;
    assert(!state_store(&fs,&b,&state));
    reject=0;
    assert(state_open(&fs,&b,1,&state)==SAVE_OK && state.generation==40);
    SaveBuild newer=b;
    newer.revision=newer.digest[0]=2;
    missing_proof=1;
    assert(state_open(&fs,&newer,1,&old)==SAVE_ERROR);
    missing_proof=0;
    assert(state_open(&fs,&newer,1,&state)==SAVE_OK);
    assert(state.memory.words[3]==-40 && state.best==400 && state.generation==41);
    assert(state_open(&fs,&b,1,&old)==SAVE_ERROR);
    assert(state_open(&fs,&newer,2,&old)==SAVE_ERROR); // Same revision, different format.
    newer.revision=newer.digest[0]=3;
    deny_backup=1;
    assert(state_open(&fs,&newer,2,&old)==SAVE_ERROR);
    assert(save_inspect(&fs,&newer,&info)==SAVE_OK && info.revision==2 && info.version==1);
    deny_backup=0;
    assert(state_open(&fs,&newer,2,&state)==SAVE_RECOVERED);
    assert(!state.memory.words[3] && state.best==400 && state.milestone==40);
    assert(save_inspect(&fs,&newer,&info)==SAVE_OK && info.revision==3 && info.version==2);
    SaveBuild other={.id="other",.revision=1,.digest={1}};
    memcpy(other.publisher,b.publisher,64);
    assert(save_score(&fs,&other,42,1));
    for (unsigned i=1;i<=12;i++) {
        leave_undo=i==5; // Simulate a cut before retiring the rollback file.
        assert(save_checkpoint(&fs,&other,42+i,i,0));
        assert(save_activate(&fs,&other,&best,&unlock)==SAVE_OK && best==42+i && unlock==i);
    }
    char backup[110];
    snprintf(backup,sizeof backup,"Saves/%.64s-other.sav.undo.0001.bak",other.publisher);
    assert(find(backup) && find(backup)->data[152]==46);
    other.digest[0]=other.revision=2;
    missing_proof=1;
    assert(save_inspect(&fs,&other,&info)==SAVE_ERROR);
    assert(save_activate(&fs,&other,&best,&unlock)==SAVE_ERROR);
    assert(!save_advance(&fs,&other));
    missing_proof=0;
    assert(save_inspect(&fs,&other,&info)==SAVE_OK && info.revision==1 && info.best==54);
    assert(state_open(&fs,&other,1,&old)==SAVE_OK && old.best==54);
    assert(state_open(&fs,&newer,2,&state)==SAVE_OK && state.best==400);
    // With no prior good generation, preserve the damaged first checkpoint
    // before resetting. A failed backup must leave the original in place.
    memset(disk,0,sizeof disk);
    assert(state_open(&fs,&b,1,&state)==SAVE_MISSING);
    state.memory.words[2]=3;
    state.best=900;
    assert(state_store(&fs,&b,&state));
    char path[96];
    snprintf(path,sizeof path,"Saves/%.64s-sample.sav.a",b.publisher);
    File *only=find(path);
    assert(only);
    only->data[164]^=1;
    snprintf(backup,sizeof backup,"%s.0001.bak",path);
    deny_backup=1;
    assert(state_open(&fs,&b,1,&old)==SAVE_ERROR && find(path)==only && !find(backup));
    deny_backup=0;
    shorten=1;
    assert(state_open(&fs,&b,1,&old)==SAVE_ERROR && find(path)==only && !find(backup));
    shorten=0;
    assert(state_open(&fs,&b,1,&old)==SAVE_RECOVERED && !find(path));
    assert(!old.best && !old.memory.words[2] && find(backup) && find(backup)->data[164]==1);
    assert(state_open(&fs,&b,1,&state)==SAVE_OK);
    memset(disk,0,sizeof disk);
    Migration plan={.from=1,.count=2,.fields={{-9,9,2},{0,8,0}}};
    for (int valid=0;valid<=1;valid++) {
        memset(disk,0,sizeof disk);
        assert(state_open(&fs,&b,1,&state)==SAVE_MISSING);
        state.best=55;
        state.memory.words[2]=-9;
        state.memory.words[0]=valid ? 8 : 9;
        assert(state_store(&fs,&b,&state));
        File original=*find(path);
        deny_backup=1;
        assert(state_upgrade(&fs,&newer,2,&plan,&old)==SAVE_ERROR);
        deny_backup=0;
        assert(state_upgrade(&fs,&newer,2,&plan,&old)==(valid ? SAVE_MIGRATED : SAVE_RECOVERED));
        assert(find(backup) && !memcmp(find(backup)->data,original.data,original.size));
        assert(state_open(&fs,&newer,2,&state)==SAVE_OK && state.best==55);
        assert(state.memory.words[0]==(valid ? -9 : 0) && state.memory.words[1]==(valid ? 8 : 0));
    }
    puts("40 non-replacing writes, stale writers, migration, readback, backup denial and isolation passed");
}
