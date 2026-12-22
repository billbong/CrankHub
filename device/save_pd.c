#include "save_pd.h"
#include "feed.h"
#include <string.h>
#include <stdio.h>

static const struct playdate_file *disk;

// A failed open or stat alone is not proof that creation is safe.
typedef struct { const char *name; int found; } Search;

static void match(const char *name,void *user) {
    Search *s=user;
    if (!strcmp(s->name,name)) s->found=1;
}

static int read_data(const char *path,uint8_t *bytes,size_t cap) {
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

static SaveResult read_record(const char *path,uint8_t *bytes,size_t size) {
    FileStat st;
    if (disk->stat(path,&st)==0) {
        if (st.isdir || st.size!=size) return SAVE_ERROR;
        return read_data(path,bytes,size)==(int)size ? SAVE_OK : SAVE_ERROR;
    }
    Search s={path+sizeof("Saves/")-1,0};
    if (disk->listfiles("Saves",match,&s,1)!=0 || s.found) return SAVE_ERROR;
    return SAVE_MISSING;
}

static int stage(const char *path,const uint8_t *bytes,size_t size) {
    SDFile *f=disk->open(path,kFileWrite);
    if (!f) return 0;
    int ok=disk->write(f,bytes,size)==(int)size && disk->flush(f)>=0;
    return disk->close(f)==0 && ok;
}

static int replace(const char *from,const char *to) {
    // Never unlink the previous record. SDK 3.1.2 documents overwrite,
    // but does not guarantee power-loss atomicity.
    return disk->rename(from,to)==0;
}

static int prior(const SaveBuild *current,unsigned rev,const uint8_t *digest) {
    char path[64];
    snprintf(path,sizeof path,"Evidence/%s-%u.crank",current->id,rev);
    const char *name=path+sizeof("Evidence/")-1;
    uint8_t wire[FEED_MAX];
    Feed feed;
    int n=read_data(path,wire,sizeof wire);
    if (n<=0 || !feed_receipt(&feed,wire,n,name) || memcmp(wire,current->publisher,64)) return 0;
    for (int i=0;i<feed.count;i++)
        if (!strcmp(feed.items[i].name,name)) return !memcmp(feed.items[i].digest,digest,64);
    return 0;
}

static int retire(const char *path) {
    return disk->unlink && disk->unlink(path,0)==0;
}

const SaveFiles *pd_save_files(const struct playdate_file *api) {
    static const SaveFiles files={read_record,stage,replace,prior,retire};
    FileStat st;
    disk=api;
    if (disk->stat("Saves",&st)==0) return st.isdir ? &files : NULL;
    return disk->mkdir("Saves")==0 ? &files : NULL;
}

static int identity(SaveBuild *out,const uint8_t approved[64],const char *name,
                     const uint8_t *package,size_t size) {
    char path[sizeof("Evidence/")+NAME_BYTES]="Evidence/";
    uint8_t wire[FEED_MAX];
    Feed feed;
    memset(out,0,sizeof *out);
    if (!disk || !package || !package_name(name)) return 0;
    strcat(path,name);
    int n=read_data(path,wire,sizeof wire);
    if (n<=0 || !feed_receipt(&feed,wire,n,name) ||
        (approved && memcmp(approved,wire,64))) return 0;
    for (int i=0;i<feed.count;i++) {
        Listing *entry=&feed.items[i];
        Package pkg;
        if (strcmp(name,entry->name)) continue;
        if (!feed_check(entry,package,size) || !package_parse(&pkg,package,size,name)) return 0;
        memcpy(out->publisher,wire,64);
        memcpy(out->id,pkg.cover.id,sizeof out->id);
        out->revision=pkg.cover.revision;
        memcpy(out->digest,entry->digest,64);
        return 1;
    }
    return 0;
}

int pd_save_identity(SaveBuild *out,const uint8_t approved[64],const char *name,
                     const uint8_t *package,size_t size) {
    return approved && identity(out,approved,name,package,size);
}

SaveResult pd_save_inspect(const struct playdate_file *api,const char *name,
                           const uint8_t *package,size_t size,SaveInfo *info,int *verified) {
    SaveBuild build;
    disk=api;
    *verified=api->stat && identity(&build,NULL,name,package,size);
    if (!*verified) return SAVE_ERROR;
    FileStat st;
    if (disk->stat("Saves",&st)!=0) {
        Search folder={"Saves/",0};
        if (!disk->listfiles("",match,&folder,1) && !folder.found) return SAVE_MISSING;
        return SAVE_ERROR;
    }
    const SaveFiles reader={.read=read_record,.prior=prior};
    return st.isdir ? save_inspect(&reader,&build,info) : SAVE_ERROR;
}

const SaveFiles *pd_save_official(const struct playdate_file *api,SaveBuild *out,
                                  const char *name,const uint8_t *package,size_t size) {
    disk=api;
    if (!api->stat || !identity(out,NULL,name,package,size)) return NULL;
    return pd_save_files(api);
}
