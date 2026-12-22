#include "save_pd.h"
#include "receipt.h"
#include <string.h>
#include <stdio.h>

static const struct playdate_file *disk;

// A failed open or stat alone is not proof that creation is safe.
typedef struct { const char *name; int found; } Search;

static void match(const char *name,void *user) {
    Search *s=user;
    if (!strcmp(s->name,name)) s->found=1;
}

static SaveResult read_record(const char *path,uint8_t *bytes,size_t size) {
    FileStat st;
    if (disk->stat(path,&st)==0) {
        if (st.isdir || st.size!=size) return SAVE_ERROR;
        return pd_read_data(disk,path,bytes,size)==(int)size ? SAVE_OK : SAVE_ERROR;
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
    char name[NAME_BYTES];
    snprintf(name,sizeof name,"%s-%u.crank",current->id,rev);
    Receipt r;
    return pd_receipt(disk,name,&r)>0 && !memcmp(r.publisher,current->publisher,64) &&
           !memcmp(r.item.digest,digest,64);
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
    Receipt r;
    Package pkg;
    memset(out,0,sizeof *out);
    if (!disk || !package || pd_receipt(disk,name,&r)<=0 ||
        (approved && memcmp(approved,r.publisher,64)) ||
        !feed_check(&r.item,package,size) || !package_parse(&pkg,package,size,name)) return 0;
    memcpy(out->publisher,r.publisher,64);
    memcpy(out->id,pkg.cover.id,sizeof out->id);
    out->revision=pkg.cover.revision;
    memcpy(out->digest,r.item.digest,64);
    return 1;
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
                                  const char *name,const uint8_t *package,size_t size,
                                  int *unavailable) {
    disk=api;
    *unavailable=0;
    if (!api->stat) return NULL;
    if (!identity(out,NULL,name,package,size)) {
        char path[sizeof("Evidence/")+NAME_BYTES];
        FileStat st;
        snprintf(path,sizeof path,"Evidence/%s",name);
        *unavailable=api->stat(path,&st)==0;
        return NULL;
    }
    const SaveFiles *files=pd_save_files(api);
    *unavailable=!files;
    return files;
}
