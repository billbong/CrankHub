// Linux SDK mock backed by the fixture's temporary data directory.
#include "../device/save_pd.h"
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>

static int fail_flush,fail_rename,fail_stat;

// Fail only the requested staging operation, leaving reads available.
static enum { SPACE_OK, SPACE_OPEN, SPACE_WRITE, SPACE_FLUSH, SPACE_RENAME } full_at;
static int space_errors;

static int pd_full(int operation) {
    if ((int)full_at!=operation) return 0;
    space_errors++;
    errno=ENOSPC;
    return 1;
}

static int pd_stat(const char *name,FileStat *out) {
    struct stat st;
    if (fail_stat || stat(name,&st)) return -1;
    out->size=st.st_size;
    out->isdir=S_ISDIR(st.st_mode);
    return 0;
}

static int pd_list(const char *path,void (*visit)(const char *,void *),void *user,int hidden) {
    assert(hidden && !strcmp(path,"Saves"));
    DIR *dir=opendir(path);
    if (!dir) return -1;
    struct dirent *entry;
    while ((entry=readdir(dir))) visit(entry->d_name,user);
    return closedir(dir);
}

static SDFile *pd_open(const char *path,FileOptions option) {
    if (option==kFileReadData) return fopen(path,"rb");
    assert(option==kFileWrite && !strcmp(path,"Saves/pending.tmp"));
    if (pd_full(SPACE_OPEN)) return NULL;
    return fopen(path,"wb");
}

static int pd_read(SDFile *f,void *bytes,unsigned n) {
    int count=(int)fread(bytes,1,n>37 ? 37 : n,f);
    return ferror(f) ? -1 : count;
}

static int pd_write(SDFile *f,const void *bytes,unsigned n) {
    if (pd_full(SPACE_WRITE)) return -1;
    return (int)fwrite(bytes,1,n-shorten,f);
}

static int pd_close(SDFile *f) { return fclose(f); }
static int pd_flush(SDFile *f) { return fail_flush || pd_full(SPACE_FLUSH) ? -1 : fflush(f); }
static int pd_mkdir(const char *name) { return mkdir(name,0700); }
static int pd_rename(const char *from,const char *to) {
    if (interrupt && !--interrupt) _exit(42);
    return fail_rename || pd_full(SPACE_RENAME) ? -1 : rename(from,to);
}

static const struct playdate_file mock={
    .stat=pd_stat,.mkdir=pd_mkdir,.listfiles=pd_list,.open=pd_open,.close=pd_close,
    .read=pd_read,.write=pd_write,.flush=pd_flush,.rename=pd_rename
};
