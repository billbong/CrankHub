#include "save.h"
#include "crc32.h"
#include <string.h>
#include <stdio.h>

// Schema 1: score only. Schema 2: 12-bit unlock above the 20-bit score.
enum { SCORE_MASK=0xfffff, MAX_UNLOCK=4095 };
// All numeric fields are little endian. No native struct padding.
enum { PUB=4, ID=68, REV=84, DIGEST=88, BEST=152, CRC=156, SIZE=160 };
// Schema 3 adds an application version, sequence and signed words before CRC.
enum { FORMAT=156, GENERATION=160, WORDS=164, CHECK=WORDS+4*GAME_WORDS, SNAP=CHECK+4 };
typedef struct {
    char path[96];
    uint8_t data[SIZE];
    int present,rollback;
} Record;

static void put(uint8_t *p,uint32_t value) {
    for (int i=0;i<4;i++) p[i]=(uint8_t)(value>>(8*i));
}

static uint32_t get(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static int digit(unsigned c) { return c>='0' && c<='9'; }

static int save_path(const SaveBuild *b,char *path) {
    if (!b || !b->revision || b->revision>9999) return 0;
    for (size_t i=0;i<64;i++) {
        unsigned c=b->publisher[i];
        if (!digit(c) && !(c>='a' && c<='f')) return 0;
    }
    size_t n=0;
    while (n<16 && b->id[n]) {
        unsigned c=(unsigned char)b->id[n];
        if (!(c>='a' && c<='z') && !(n && digit(c))) return 0;
        n++;
    }
    if (!n || n==16) return 0;
    // A single canonical name per publisher/game, independent of revision.
    memcpy(path,"Saves/",6);
    memcpy(path+6,b->publisher,64);
    path[70]='-';
    memcpy(path+71,b->id,n);
    memcpy(path+71+n,".sav",5);

    return 1;
}

static SaveResult fetch(const SaveFiles *fs,const SaveBuild *b,Record *r,int *damaged) {
    if (!save_path(b,r->path)) return SAVE_ERROR;
    uint8_t *p=r->data;
    r->rollback=0;
    SaveResult result=fs->read(r->path,p,SIZE);
    if (result==SAVE_MISSING) {
        char undo[104];
        snprintf(undo,sizeof undo,"%s.undo",r->path);
        result=fs->read(undo,p,SIZE);
        r->rollback=result==SAVE_OK;
    }
    r->present=result==SAVE_OK;
    if (!r->present) return result;
    if (memcmp(p,"CHS",3) || (p[3]!=1 && p[3]!=2) ||
        memcmp(p+PUB,b->publisher,64) || memcmp(p+ID,b->id,strlen(b->id)+1) ||
        !get(p+REV) || get(p+REV)>9999) return SAVE_ERROR;
    if (get(p+CRC)!=crc32_bytes(p,CRC)) {
        if (damaged) *damaged=1;
        return SAVE_ERROR;
    }
    if ((p[3]==1 && get(p+BEST)>999999) || (get(p+BEST)&SCORE_MASK)>999999) return SAVE_ERROR;
    return SAVE_OK;
}

static int active(const Record *r,const SaveBuild *b) {
    return get(r->data+REV)==b->revision && !memcmp(r->data+DIGEST,b->digest,64);
}

// Even an intact CRC cannot establish which previous package wrote a score.
static int predecessor(const SaveFiles *fs,const SaveBuild *b,const Record *r) {
    unsigned rev=get(r->data+REV);
    return rev<b->revision && fs->prior && fs->prior(b,rev,r->data+DIGEST);
}

static SaveResult legacy_info(const SaveFiles *fs,const SaveBuild *b,SaveInfo *out) {
    Record r;
    SaveResult status=fetch(fs,b,&r,NULL);
    if (status!=SAVE_OK) return status;
    unsigned revision=get(r.data+REV);
    if (!active(&r,b) && (revision==b->revision || !fs->prior ||
        !fs->prior(b,revision,r.data+DIGEST))) return SAVE_ERROR;
    unsigned packed=get(r.data+BEST);
    *out=(SaveInfo){revision,packed&SCORE_MASK,packed>>20,0};
    return SAVE_OK;
}

SaveResult save_progress(const SaveFiles *fs,const SaveBuild *b,unsigned *best,unsigned *milestone) {
    Record r;
    SaveResult result=fetch(fs,b,&r,NULL);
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

static const char stage[]="Saves/pending.tmp";

static int matches(const SaveFiles *fs,const char *path,const uint8_t *expected,size_t size) {
    uint8_t check[SNAP];
    return fs->read(path,check,size)==SAVE_OK && !memcmp(check,expected,size);
}

static int staged(const SaveFiles *fs,const uint8_t *bytes,size_t size) {
    return fs->write(stage,bytes,size) && matches(fs,stage,bytes,size);
}

// A cut after publication can leave a second copy of the previous record.
// Keep that copy under a fresh backup name before reusing the rollback path.
static int reserve_undo(const SaveFiles *fs,const char *undo,const SaveBuild *b) {
    uint8_t copy[SIZE],check[SIZE];
    SaveResult found=fs->read(undo,copy,SIZE);
    if (found==SAVE_MISSING) return 1;
    if (found!=SAVE_OK || memcmp(copy,"CHS",3) || (copy[3]!=1 && copy[3]!=2) ||
        memcmp(copy+PUB,b->publisher,64) || memcmp(copy+ID,b->id,strlen(b->id)+1)) return 0;
    for (unsigned i=1;i<=9999;i++) {
        char path[120];
        snprintf(path,sizeof path,"%s.%04u.bak",undo,i);
        SaveResult result=fs->read(path,check,SIZE);
        if (result==SAVE_ERROR) return 0;
        if (result==SAVE_MISSING)
            return matches(fs,undo,copy,SIZE) && fs->replace(undo,path) && matches(fs,path,copy,SIZE);
    }
    return 0;
}

static int commit(const SaveFiles *fs,const Record *r,const SaveBuild *b,uint32_t packed,int recovering) {
    uint8_t p[SIZE];
    memset(p,0,SIZE);
    memcpy(p,"CHS",3);
    p[3]=packed>SCORE_MASK ? 2 : 1;
    memcpy(p+PUB,b->publisher,64);
    memcpy(p+ID,b->id,strlen(b->id));
    put(p+REV,b->revision);
    memcpy(p+DIGEST,b->digest,64);
    put(p+BEST,packed);
    put(p+CRC,crc32_bytes(p,CRC));
    if (r->rollback || !staged(fs,p,SIZE) ||
        (recovering && !matches(fs,r->path,r->data,SIZE))) return 0;
    if (fs->replace(stage,r->path)) return 1;

    // Some device filesystems reject rename onto an existing name. Only
    // rotate if both the old record and the staged replacement still match.
    if (!r->present || !fs->retire || !matches(fs,r->path,r->data,SIZE) ||
        !matches(fs,stage,p,SIZE)) return 0;
    char undo[104];
    uint8_t check[SIZE];
    snprintf(undo,sizeof undo,"%s.undo",r->path);
    if (!reserve_undo(fs,undo,b) || !fs->replace(r->path,undo)) return 0;
    if (!matches(fs,undo,r->data,SIZE) || !fs->replace(stage,r->path)) {
        if (fs->read(r->path,check,SIZE)==SAVE_MISSING) fs->replace(undo,r->path);
        return 0;
    }
    if (!matches(fs,r->path,p,SIZE)) return 0;
    if (matches(fs,undo,r->data,SIZE)) fs->retire(undo);
    return 1;
}

// Single writer. Only publish to a confirmed absent name. An interrupted
// recovery may already have published this exact copy before reset failed.
static int preserve(const SaveFiles *fs,const char *base,const uint8_t *data,size_t size) {
    char path[110];
    uint8_t copy[SNAP];
    for (unsigned i=1;i<=9999;i++) {
        snprintf(path,sizeof path,"%s.%04u.bak",base,i);
        SaveResult result=fs->read(path,copy,size);
        if (result==SAVE_ERROR) return 0;
        if (result==SAVE_OK) {
            if (!memcmp(copy,data,size)) return 1;
            continue;
        }
        return result==SAVE_MISSING && staged(fs,data,size) &&
               fs->replace(stage,path) && matches(fs,path,data,size);
    }
    return 0;
}

SaveResult save_activate(const SaveFiles *fs,const SaveBuild *b,unsigned *best,unsigned *milestone) {
    // A package which drops its format declaration must not fork progress.
    char path[96];
    uint8_t check[SNAP];
    if (!save_path(b,path)) return SAVE_ERROR;
    size_t end=strlen(path);
    for (int i=0;i<2;i++) {
        strcpy(path+end,i ? ".b" : ".a");
        if (fs->read(path,check,SNAP)!=SAVE_MISSING) return SAVE_ERROR;
    }
    Record r;
    int damaged=0;
    SaveResult result=fetch(fs,b,&r,&damaged);
    if ((result==SAVE_OK || damaged) && !active(&r,b) && !predecessor(fs,b,&r))
        return SAVE_ERROR;
    if (r.rollback && (result==SAVE_OK || damaged)) {
        char undo[104];
        snprintf(undo,sizeof undo,"%s.undo",r.path);
        if (!matches(fs,undo,r.data,SIZE) || fs->read(r.path,check,SIZE)!=SAVE_MISSING ||
            !fs->replace(undo,r.path) || !matches(fs,r.path,r.data,SIZE)) return SAVE_ERROR;
        r.rollback=0;
    }
    if (damaged) {
        if (!matches(fs,r.path,r.data,SIZE) || !preserve(fs,r.path,r.data,SIZE) ||
            !commit(fs,&r,b,0,1)) return SAVE_ERROR;
        *best=*milestone=0;
        return SAVE_RECOVERED;
    }
    if (result!=SAVE_OK) return result;
    if (!active(&r,b)) {
        if (!commit(fs,&r,b,get(r.data+BEST),0)) return SAVE_ERROR;
        return save_progress(fs,b,best,milestone);
    }
    *best=get(r.data+BEST)&SCORE_MASK;
    *milestone=get(r.data+BEST)>>20;
    return SAVE_OK;
}

int save_checkpoint(const SaveFiles *fs,const SaveBuild *b,unsigned best,unsigned milestone,int create) {
    Record r;
    if (best>999999 || milestone>MAX_UNLOCK) return 0;
    SaveResult result=fetch(fs,b,&r,NULL);
    if (create) {
        if (result!=SAVE_MISSING) return 0;
    } else {
        if (result!=SAVE_OK || !active(&r,b)) return 0;
        uint32_t old=get(r.data+BEST);
        if (best<(old&SCORE_MASK)) return 0;
        if (milestone<(old>>20)) milestone=old>>20;
    }
    return commit(fs,&r,b,best | (uint32_t)milestone<<20,0);
}

int save_score(const SaveFiles *fs,const SaveBuild *b,unsigned best,int create) {
    return save_checkpoint(fs,b,best,0,create);
}

int save_advance(const SaveFiles *fs,const SaveBuild *b) {
    Record r;
    if (fetch(fs,b,&r,NULL)!=SAVE_OK || !predecessor(fs,b,&r)) return 0;
    return commit(fs,&r,b,get(r.data+BEST),0);
}

// Schema 3 stores the whole checkpoint in either of two generation slots.
// A torn stage is never a candidate. No replacement of an existing name is
// required. Never remove the current good generation, even after staging.
typedef struct {
    char path[96];
    uint8_t data[SNAP];
    SaveResult status;
} Slot;

typedef struct {
    Slot slots[2];
    int current,bad;
} Pair;

static int scan(const SaveFiles *fs,const SaveBuild *b,Pair *pair) {
    pair->current=pair->bad=-1;
    for (int i=0;i<2;i++) {
        Slot *s=&pair->slots[i];
        if (!save_path(b,s->path)) return 0;
        strcat(s->path,i ? ".b" : ".a");
        uint8_t *p=s->data;
        s->status=fs->read(s->path,p,SNAP);
        if (s->status==SAVE_MISSING) continue;
        if (s->status!=SAVE_OK || memcmp(p,"CHS\3",4) ||
            memcmp(p+PUB,b->publisher,64) || memcmp(p+ID,b->id,strlen(b->id)+1)) return 0;
        unsigned rev=get(p+REV);
        if (!rev || rev>b->revision) return 0;
        if (rev==b->revision) {
            if (memcmp(p+DIGEST,b->digest,64)) return 0;
        } else if (!fs->prior || !fs->prior(b,rev,p+DIGEST)) return 0;
        if (get(p+CHECK)!=crc32_bytes(p,CHECK)) {
            if (pair->bad>=0 || !matches(fs,s->path,p,SNAP)) return 0;
            pair->bad=i;
            continue;
        }
        if (!get(p+FORMAT) || get(p+FORMAT)>65535 || !get(p+GENERATION) ||
            (get(p+BEST)&SCORE_MASK)>999999) return 0;
        if (pair->current>=0) {
            unsigned previous=get(pair->slots[pair->current].data+GENERATION);
            if (previous==get(p+GENERATION)) return 0;
            if (previous>get(p+GENERATION)) continue;
        }
        pair->current=i;
    }
    return 1;
}

SaveResult save_inspect(const SaveFiles *fs,const SaveBuild *b,SaveInfo *out) {
    Pair pair;
    if (!scan(fs,b,&pair) || pair.bad>=0) return SAVE_ERROR;
    if (pair.current<0) return legacy_info(fs,b,out);
    const uint8_t *p=pair.slots[pair.current].data;
    unsigned packed=get(p+BEST);
    *out=(SaveInfo){get(p+REV),packed&SCORE_MASK,packed>>20,get(p+FORMAT)};
    return SAVE_OK;
}

static int publish_state(const SaveFiles *fs,const SaveBuild *b,SaveState *state,const Pair *pair) {
    if (!state->memory.version || state->memory.version>65535 || state->best>999999 ||
        state->milestone>MAX_UNLOCK || state->generation==UINT32_MAX) return 0;
    uint8_t data[SNAP]={0};
    memcpy(data,"CHS\3",4);
    memcpy(data+PUB,b->publisher,64);
    memcpy(data+ID,b->id,strlen(b->id));
    put(data+REV,b->revision);
    memcpy(data+DIGEST,b->digest,64);
    put(data+BEST,state->best | (state->milestone<<20));
    put(data+FORMAT,state->memory.version);
    put(data+GENERATION,state->generation+1);
    for (int i=0;i<GAME_WORDS;i++) put(data+WORDS+i*4,(uint32_t)state->memory.words[i]);
    put(data+CHECK,crc32_bytes(data,CHECK));
    if (!staged(fs,data,SNAP)) return 0;
    for (int i=0;i<2;i++) {
        const Slot *s=&pair->slots[i];
        if (s->status==SAVE_OK) {
            if (!matches(fs,s->path,s->data,SNAP)) return 0;
        } else {
            uint8_t check[SNAP];
            if (fs->read(s->path,check,SNAP)!=SAVE_MISSING) return 0;
        }
    }
    int next=pair->current>=0 ? 1-pair->current : pair->bad==0 ? 1 : 0;
    const Slot *target=&pair->slots[next];
    if (target->status==SAVE_OK && (!fs->retire || !fs->retire(target->path))) return 0;
    if (!fs->replace(stage,target->path) || !matches(fs,target->path,data,SNAP)) return 0;
    if (pair->current<0 && pair->bad>=0) {
        const Slot *bad=&pair->slots[pair->bad];
        if (!matches(fs,bad->path,bad->data,SNAP) || !fs->retire || !fs->retire(bad->path)) return 0;
    }
    state->generation++;
    return 1;
}

int state_store(const SaveFiles *fs,const SaveBuild *b,SaveState *state) {
    Pair pair;
    if (!scan(fs,b,&pair) || pair.bad>=0) return 0;
    if (pair.current>=0) {
        const uint8_t *p=pair.slots[pair.current].data;
        unsigned packed=get(p+BEST);
        if (get(p+GENERATION)!=state->generation || get(p+REV)!=b->revision ||
            get(p+FORMAT)!=state->memory.version || state->best<(packed&SCORE_MASK) ||
            state->milestone<(packed>>20)) return 0;
    } else if (state->generation) return 0;
    return publish_state(fs,b,state,&pair);
}

SaveResult state_open(const SaveFiles *fs,const SaveBuild *b,unsigned version,SaveState *state) {
    return state_upgrade(fs,b,version,NULL,state);
}

static int32_t signed_word(const uint8_t *p) {
    uint32_t word=get(p);
    return word<=INT32_MAX ? (int32_t)word : -1-(int32_t)~word;
}

static int project(const Migration *m,const uint8_t *p,GameMemory *memory) {
    if (!m || m->from!=get(p+FORMAT) || !m->count || m->count>GAME_WORDS) return 0;
    for (unsigned i=0;i<m->count;i++) {
        unsigned index=m->fields[i].source;
        if (index>=GAME_WORDS) return 0;
        int32_t value=signed_word(p+WORDS+4*index);
        if (value<m->fields[i].low || value>m->fields[i].high) return 0;
    }
    for (unsigned i=0;i<m->count;i++)
        memory->words[i]=signed_word(p+WORDS+4*m->fields[i].source);
    return 1;
}

SaveResult state_upgrade(const SaveFiles *fs,const SaveBuild *b,unsigned version,
                         const Migration *plan,SaveState *state) {
    Pair pair;
    if (!version || version>65535 || !scan(fs,b,&pair)) return SAVE_ERROR;
    *state=(SaveState){.memory.version=version};
    SaveResult result=SAVE_OK;
    int migrate=0;
    if (pair.current<0) {
        // Leave an older score-only file untouched as the upgrade backup.
        SaveInfo old;
        SaveResult status=legacy_info(fs,b,&old);
        if (status==SAVE_ERROR || (status==SAVE_OK && old.revision>=b->revision)) return SAVE_ERROR;
        if (status==SAVE_MISSING && pair.bad<0) return SAVE_MISSING;
        if (status==SAVE_OK) {
            state->best=old.best;
            state->milestone=old.milestone;
        }
        migrate=1;
    } else {
        const Slot *current=&pair.slots[pair.current];
        const uint8_t *p=current->data;
        unsigned format=get(p+FORMAT);
        migrate=get(p+REV)!=b->revision;
        state->generation=get(p+GENERATION);
        state->best=get(p+BEST)&SCORE_MASK;
        state->milestone=get(p+BEST)>>20;
        if (format==version) {
            for (int i=0;i<GAME_WORDS;i++) {
                state->memory.words[i]=signed_word(p+WORDS+i*4);
            }
        } else {
            if (!migrate || format>version || !preserve(fs,current->path,p,SNAP)) return SAVE_ERROR;
            result=project(plan,p,&state->memory) ? SAVE_MIGRATED : SAVE_RECOVERED;
        }
    }
    if (pair.bad>=0) {
        const Slot *bad=&pair.slots[pair.bad];
        if (!preserve(fs,bad->path,bad->data,SNAP)) return SAVE_ERROR;
        if (result==SAVE_OK) result=pair.current<0 ? SAVE_RECOVERED : SAVE_RESTORED;
        migrate=1;
    }
    if (migrate && !publish_state(fs,b,state,&pair)) return SAVE_ERROR;
    return result;
}
