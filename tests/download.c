#include "download.h"
#include <assert.h>
#include <dirent.h>
#include "ink.h"
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

static Arcade arcade;
static uint8_t pixels[PIXELS_BYTES],wire[WIRE_MAX+1],payload[WIRE_MAX+1],disk[PACKAGE_LIMIT+1];
static uint8_t rejected[PIXELS_BYTES];
static int custom,proof;
static uint8_t index_bytes[FEED_MAX];
static unsigned index_size;
static const char *storage;
static const char *game = "ricochet-1.crank";
static int handle,active,done,opens,commits,cleanup,local,mode,has_file;
static unsigned size,cursor,stored,now;
static HTTPConnectionCallback *complete;
static AccessRequestCallback *grant;
static void *cookie;
enum { NORMAL, DENY, ASK, STALL, DAMAGE, TRUNCATE, WRITE_FAIL, READ_FAIL, NO_RENAME, SHORT_PROOF, NOT_FOUND, BAD_INDEX };

static enum accessReply request(const char *host,int port,bool tls,const char *why,
                                AccessRequestCallback *cb,void *context) {
    assert(!strcmp(host,local ? "192.168.1.10" : "raw.githubusercontent.com"));
    assert(port==(local ? 8080 : 443) && tls==!local && why);
    grant=cb;
    cookie=context;
    return mode==ASK ? kAccessAsk : mode==DENY ? kAccessDeny : kAccessAllow;
}
static HTTPConnection *connection(const char *host,int port,bool tls) {
    (void)host; (void)port; (void)tls;
    assert(!active);
    active=1; opens++;
    return (HTTPConnection *)&active;
}
static void release(HTTPConnection *c) { assert(c && active); active=0; }
static void close_http(HTTPConnection *c) { assert(c && active); }
static void setting(HTTPConnection *c,int n) { assert(c && n>0); }
static void keep(HTTPConnection *c,bool yes) { assert(c && !yes); }
static void set_complete(HTTPConnection *c,HTTPConnectionCallback *cb) { assert(c); complete=cb; }
static void set_closed(HTTPConnection *c,HTTPConnectionCallback *cb) { (void)c; (void)cb; }
static PDNetErr get(HTTPConnection *c,const char *path,const char *headers,size_t n) {
    assert(c && !n && !headers);
    const char *prefix=local ? "/feed/" : "/billbong/CrankHub/catalog/feed/";
    assert(!strncmp(path,prefix,strlen(prefix)));
    const char *name=path+strlen(prefix);
    int index=!strcmp(name,"index.txt");
    char expected[64];
    snprintf(expected,sizeof expected,"%s.txt",game);
    assert(index || !strcmp(name,expected));
    char filename[90];
    snprintf(filename,sizeof filename,"feed/%s",name);
    FILE *f=fopen(custom && index ? "build/custom-index.txt" : filename,"rb");
    assert(f);
    size=(unsigned)fread(payload,1,sizeof payload,f);
    assert(feof(f) && fclose(f)==0);
    if ((mode==DAMAGE && !index) || (mode==BAD_INDEX && index)) payload[210]^=1;
    if (mode==TRUNCATE && !index) size--;
    cursor=0;
    if (mode!=STALL) complete(c);
    return NET_OK;
}
static int status(HTTPConnection *c) { assert(c); return mode==NOT_FOUND ? 404 : 200; }
static PDNetErr error(HTTPConnection *c) { assert(c); return NET_OK; }
static size_t available(HTTPConnection *c) { assert(c); return mode==STALL ? 0 : size-cursor; }
static int read_http(HTTPConnection *c,void *p,unsigned n) {
    assert(c && n<=size-cursor);
    if (n>241) n=241;
    memcpy(p,payload+cursor,n); cursor+=n;
    return (int)n;
}
static void storage_path(char *out,size_t cap,const char *path) {
    assert((!strncmp(path,"Cartridges/",11) && !strcmp(path+11,game)) ||
           (!strncmp(path,"Evidence/",9) && !strcmp(path+9,game)) ||
           !strcmp(path,"Evidence/.index.part") || !strcmp(path,"Evidence"));
    int n=snprintf(out,cap,"%s/%s",storage,path);
    assert(n>0 && (size_t)n<cap);
}
static int mkdir_file(const char *path) {
    assert(!strcmp(path,"Evidence"));
    if (!storage) return 0;
    char name[4096];
    storage_path(name,sizeof name,path);
    return mkdir(name,0700);
}
static int scans,stages,grow,stat_error;
static int list_files(const char *path,void (*visit)(const char *,void *),void *user,int hidden) {
    assert(hidden);
    if (!strcmp(path,"Cartridges")) scans++;
    if (!storage) return 0;
    char name[4096];
    int n=snprintf(name,sizeof name,"%s/%s",storage,path);
    assert(n>0 && (size_t)n<sizeof name);
    DIR *dir=opendir(name);
    if (!dir) return -1;
    struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (!strcmp(entry->d_name,".") || !strcmp(entry->d_name,"..")) continue;
        // SDK directory names have a trailing slash.
        char child[4096];
        n=snprintf(child,sizeof child,"%s/%s",name,entry->d_name);
        assert(n>0 && (size_t)n<sizeof child);
        struct stat st;
        assert(!stat(child,&st));
        if (S_ISDIR(st.st_mode)) {
            n=snprintf(child,sizeof child,"%s/",entry->d_name);
            assert(n>0 && (size_t)n<sizeof child);
            visit(child,user);
        } else visit(entry->d_name,user);
    }
    return closedir(dir);
}
static int stat_file(const char *path,FileStat *out) {
    if (storage) {
        char name[4096];
        int n=snprintf(name,sizeof name,"%s/%s",storage,path);
        assert(n>0 && (size_t)n<sizeof name);
        struct stat st;
        if (stat(name,&st)) return -1;
        out->isdir=S_ISDIR(st.st_mode);
        out->size=st.st_size;
        if (!strcmp(path,"Cartridges/assets/.fixture")) {
            if (stat_error) return -1;
            if (grow && scans==2) out->size++;
        }
        return 0;
    }
    if (!strcmp(path,"Evidence")) return -1;
    assert(!strcmp(path,"Cartridges/ricochet-1.crank"));
    return has_file ? 0 : -1;
}
static SDFile *open_file(const char *path, FileOptions option) {
    if (option==kFileWrite) stages++;
    proof=!strcmp(path,"Evidence/.index.part");
    assert(!handle && (proof || !strcmp(path,"Cartridges/.crankhub.part")));
    if (proof) {
        if (option==kFileWrite) index_size=0;
        else assert(option==kFileReadData);
    } else if (option==kFileWrite) stored=0;
    else assert(option==kFileReadData);
    cursor=0;
    handle=1;
    return &handle;
}
static int write_file(SDFile *f,const void *p,unsigned n) {
    assert(f==&handle && handle && n<=PACKAGE_LIMIT);
    if (proof) {
        assert(n<=FEED_MAX);
        if (mode==SHORT_PROOF) n--;
        memcpy(index_bytes,p,n);
        index_size=n;
        return (int)n;
    }
    if (mode==WRITE_FAIL) n--;
    memcpy(disk,p,n);
    stored=n;
    return (int)n;
}
static int read_file(SDFile *f,void *p,unsigned n) {
    assert(f==&handle && handle);
    if (mode==READ_FAIL) return -1;
    unsigned limit=proof ? index_size : stored;
    if (n>limit-cursor) n=limit-cursor;
    if (n>137) n=137;
    memcpy(p,(proof ? index_bytes : disk)+cursor,n);
    cursor+=n;
    return (int)n;
}
static int flush_file(SDFile *f) { assert(f && handle); return 0; }
static int close_file(SDFile *f) { assert(f && handle); handle=0; return 0; }
static int remove_file(const char *name,int recursive) {
    if (!strcmp(name,"Evidence/.index.part")) return 0;
    assert(!recursive && !strcmp(name,"Cartridges/.crankhub.part"));
    cleanup++; return 0;
}
static int move_file(const char *src,const char *dest) {
    if (!strcmp(src,"Evidence/.index.part")) {
        assert(!handle && !has_file && !strncmp(dest,"Evidence/",9) && !strcmp(dest+9,game));
        if (storage) {
            char name[4096];
            storage_path(name,sizeof name,dest);
            char part[4096];
            storage_path(part,sizeof part,src);
            FILE *f=fopen(part,"wbx");
            assert(f && fwrite(index_bytes,1,index_size,f)==index_size && !fclose(f));
            assert(!rename(part,name));
        }
        return 0;
    }
    assert(!handle && !has_file && !strcmp(src,"Cartridges/.crankhub.part"));
    if (storage) {
        // Publish only the mock disk bytes after the real installer readback.
        char name[4096];
        storage_path(name,sizeof name,dest);
        FILE *f=fopen(name,"wbx");
        assert(f && stored && fwrite(disk,1,stored,f)==stored);
        assert(!fclose(f));
    } else assert(!strcmp(dest,"Cartridges/ricochet-1.crank"));
    if (mode==NO_RENAME) return -1;
    commits++;
    return 0;
}

static int cycle(Input in) {
    now+=20;
    in.ms=now;
    int result=downloads_frame(in,pixels);
    if (result==1) done++;
    return result;
}
static void snapshot(const char *name) {
    FILE *f=fopen(name,"wb");
    assert(f);
    fputs("P4\n400 240\n",f);
    for (int y=0;y<240;y++) for (int x=0;x<50;x++) fputc(~pixels[y*STRIDE+x]&255,f);
    fclose(f);
}
static void expect_problem(const char *reason) {
    uint8_t reference[PIXELS_BYTES];
    canvas(reference,0);
    centered(84,reason,2,1);
    assert(!memcmp(reference+84*STRIDE,pixels+84*STRIDE,14*STRIDE));
}
int main(int argc,char **argv) {
    struct playdate_http http={.requestAccess=request,.newConnection=connection,.release=release,
        .setConnectTimeout=setting,.setReadTimeout=setting,.setReadBufferSize=setting,
        .setKeepAlive=keep,.setRequestCompleteCallback=set_complete,.setConnectionClosedCallback=set_closed,
        .get=get,.getResponseStatus=status,.getError=error,.getBytesAvailable=available,.read=read_http,.close=close_http};
    struct playdate_network network={.http=&http};
    struct playdate_file file={.listfiles=list_files,.stat=stat_file,.mkdir=mkdir_file,.flush=flush_file,.open=open_file,.close=close_file,.write=write_file,
        .read=read_file,.unlink=remove_file,.rename=move_file};
    PlaydateAPI api={.network=&network,.file=&file};
    Input a={.a=1},b={.b=1},down={.vertical=1},idle={0};
    if (argc==4) {
        storage=argv[2];
        game=argv[3];
        int quota=!strcmp(argv[1],"--quota"),slots=!strcmp(argv[1],"--slots");
        grow=!strcmp(argv[1],"--grow");
        stat_error=!strcmp(argv[1],"--bad-stat");
        if (slots) arcade.count=SLOT_LIMIT;
        if (!strcmp(argv[1],"--failed-update")) mode=SHORT_PROOF;
        else if (!strcmp(argv[1],"--short-game")) mode=WRITE_FAIL;
        else assert(quota || slots || grow || stat_error || !strcmp(argv[1],"--revision"));
        downloads_open(&api,&arcade,wire);
        cycle(a);
        for (int j=0;j<10;j++) cycle(idle);
        assert(!strcmp(downloads_name(),game));
        cycle(a);
        for (int j=0;j<25;j++) if (cycle(idle)) break;
        assert(!handle && !active && done==commits);
        if (quota || slots || grow || stat_error) {
            expect_problem(slots ? "ALL 6 GAME SLOTS FULL" :
                           stat_error ? "CANNOT CHECK GAME STORAGE" : "32 MIB GAME LIMIT");
            assert(opens==1+grow && !stages && !commits && !cleanup);
        } else {
            assert(opens==2 && commits==(mode==NORMAL) && cleanup==(mode!=NORMAL));
            assert(scans==2);
            if (mode!=NORMAL) expect_problem("CHECK STORAGE OR FILE");
        }
        downloads_close();
        return 0;
    }
    if (argc==3 && !strcmp(argv[1],"--verify")) {
        storage=argv[2];
        for (int i=0;i<2;i++) {
            game=i ? "ricochet-1.crank" : "skywire-1.crank";
            char path[4096];
            snprintf(path,sizeof path,"%s/Evidence/%s",storage,game);
            FILE *f=fopen(path,"rb");
            Feed feed;
            assert(f && feed_parse(&feed,wire,fread(wire,1,sizeof wire,f)) && feed.official);
            assert(!fclose(f));
            snprintf(path,sizeof path,"%s/Cartridges/%s",storage,game);
            f=fopen(path,"rb");
            assert(f);
            size_t n=fread(disk,1,sizeof disk,f);
            assert(!fclose(f));
            int verified=0;
            for (int j=0;j<feed.count;j++)
                if (!strcmp(feed.items[j].name,game)) verified=feed_check(&feed.items[j],disk,n);
            assert(verified);
        }
        puts("Both retained official indexes and installed packages verified offline");
        return 0;
    }
    if (argc==3 && (!strcmp(argv[1],"--install") || !strcmp(argv[1],"--short-proof"))) {
        storage=argv[2];
        for (int i=0;i<2;i++) {
            game=i ? "ricochet-1.crank" : "skywire-1.crank";
            if (i && !strcmp(argv[1],"--short-proof")) mode=SHORT_PROOF;
            downloads_open(&api,&arcade,wire);
            cycle(a);
            for (int j=0;j<10;j++) cycle(idle);
            if (i) { cycle(down); }
            assert(!strcmp(downloads_name(),game));
            cycle(a);
            for (int j=0;j<25;j++) if (cycle(idle)) break;
            if (mode==SHORT_PROOF) {
                assert(!handle && !active && commits==1 && done==1 && cleanup==1);
                downloads_close();
                return 0;
            }
            assert(!handle && !active && commits==i+1 && done==i+1);
            downloads_close();
            printf("Installed %s (%u bytes) through mock HTTP\n",game,stored);
        }
        assert(opens==4);
        return 0;
    }
    assert(argc==1);
    for (int test=0;test<=BAD_INDEX+2;test++) {
        mode=test<=BAD_INDEX ? test : NORMAL;
        local=test==BAD_INDEX+1;
        has_file=test==BAD_INDEX+2;
        int previous=commits;
        downloads_open(&api,&arcade,wire);
        cycle(idle);
        if (!test) snapshot("build/source.pbm");
        if (local) { cycle(down); cycle(a); snapshot("build/address.pbm"); }
        cycle(a);
        if (mode==ASK) {
            assert(cycle(b)==-1);
            grant(true,cookie);
            assert(!active);
            continue;
        }
        for (int j=0;j<10;j++) cycle(idle);
        if (mode==STALL) { now+=46000; cycle(idle); }
        assert(!active);
        if (mode==BAD_INDEX) memcpy(rejected,pixels,sizeof rejected);
        if (mode==DENY || mode==STALL || mode==NOT_FOUND || mode==BAD_INDEX) {
            assert(cycle(b)==-1 && previous==commits);
            continue;
        }
        cycle(down);
        assert(!strcmp(downloads_name(),"ricochet-1.crank"));
        if (!test) snapshot("build/list.pbm");
        cycle(a);
        for (int j=0;j<25;j++) if (cycle(idle)) break;
        assert(!handle && !active && commits==previous+(mode==NORMAL && !has_file));
        downloads_close();
    }
    assert(done==2 && commits==2 && cleanup==4);
    downloads_open(&api,&arcade,wire);
    mode=STALL;
    cycle(a); cycle(idle); assert(active);
    assert(cycle(b)==-1 && !active);
    // The same valid third-party signature must fail on GitHub and require LAN consent.
    custom=1;
    mode=NORMAL;
    has_file=0;
    for (int attempt=0;attempt<3;attempt++) {
        local=attempt!=0;
        int before=opens;
        downloads_open(&api,&arcade,wire);
        if (local) { cycle(down); cycle(a); }
        cycle(a);
        for (int j=0;j<10;j++) cycle(idle);
        assert(!active && opens==before+1 && commits==2);
        if (!local) {
            assert(!memcmp(rejected,pixels,sizeof rejected));
            assert(cycle(b)==-1);
            continue;
        }
        cycle(down);
        assert(!strcmp(downloads_name(),"skywire-1.crank"));
        if (attempt==1) {
            assert(cycle(b)==-1 && !active && commits==2);
            continue;
        }
        cycle(a); // Explicitly accept the publisher after reopening.
        cycle(down);
        assert(!strcmp(downloads_name(),"ricochet-1.crank") && opens==before+1);
        cycle(a);
        for (int j=0;j<25;j++) if (cycle(idle)) break;
        assert(!handle && !active && opens==before+2 && done==3 && commits==3);
        downloads_close();
    }
    printf("Catalog integration passed, %d connections, three installs and custom publisher checks\n",opens);
}
