#include "download.h"
#include <assert.h>
#include <dirent.h>
#include "ink.h"
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include "../sdk/catalog_http.h"

static Arcade arcade;
static uint8_t pixels[PIXELS_BYTES],wire[WIRE_MAX+1],disk[PACKAGE_LIMIT+1];
static uint8_t rejected[PIXELS_BYTES];
static int proof;
static uint8_t index_bytes[FEED_MAX];
static unsigned index_size;
static const char *storage;
static int handle,done,commits,cleanup,has_file;
static unsigned stored,now;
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
    if (!strcmp(path,"Evidence") || !strncmp(path,"Evidence/",9)) return -1;
    assert(!strcmp(path,"Cartridges/ricochet-1.crank"));
    return has_file ? 0 : -1;
}
static SDFile *open_file(const char *path, FileOptions option) {
    if (option==kFileWrite) stages++;
    if (storage && !strncmp(path,"Evidence/",9) && !strcmp(path+9,game)) {
        assert(!handle && option==kFileReadData);
        char name[4096];
        storage_path(name,sizeof name,path);
        FILE *f=fopen(name,"rb");
        assert(f);
        index_size=fread(index_bytes,1,sizeof index_bytes,f);
        assert(!fclose(f));
        proof=1;
    } else proof=!strcmp(path,"Evidence/.index.part");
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
        if (mode==PROOF_RENAME) return -1;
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

static PlaydateAPI *sdk;
static int choosing;
static void open_picker(PlaydateAPI *api) {
    sdk=api;
    choosing=1;
    home(&arcade,0);
    assert(browse(&arcade,(Input){.vertical=-1})==STAY && arcade.page==SOURCES);
}
static int cycle(Input in) {
    now+=20;
    in.ms=now;
    if (choosing) {
        if (browse(&arcade,in)!=DOWNLOAD) {
            arcade_draw(&arcade,pixels);
            return arcade.page==SOURCES ? 0 : -1;
        }
        downloads_open(sdk,&arcade,wire);
        choosing=0;
        in=(Input){.ms=now};
    }
    int result=downloads_frame(in,pixels);
    if (result==CHOOSE_SOURCE) {
        choosing=1;
        arcade_draw(&arcade,pixels);
        return 0;
    }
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
// Published Ricochet 10 versus local revisions. No test may fetch a payload.
static void compare_rows(PlaydateAPI *api) {
    Input a={.a=1},idle={0};
    const char *labels[]={"GET","UPDATE","LOCAL NEWER","INSTALLED","UPDATE","GET"};
    for (int i=0;i<6;i++) {
        arcade=(Arcade){.count=2};
        arcade.covers[0]=(Cover){.id="ricochetx",.revision=11};
        arcade.covers[1]=(Cover){.id="rico",.revision=1};
        if (i && i!=5) arcade.covers[1]=(Cover){.id="ricochet",.revision=9};
        if (i==2) arcade.covers[0]=(Cover){.id="ricochet",.revision=11};
        if (i==3) arcade.covers[1].revision=10;
        if (i==4) arcade.skipped=1;
        if (i==5) arcade.count=SLOT_LIMIT;
        open_picker(api);
        cycle(a);
        for (int j=0;j<20;j++) cycle(idle);
        assert(opens==i+1 && !active);
        uint8_t ref[PIXELS_BYTES];
        canvas(ref,1);
        text(190,55,i==2 ? "R0011" : "R0010",1,0);
        text(260,55,labels[i],1,0);
        for (int y=55;y<62;y++) assert(!memcmp(ref+y*STRIDE+23,pixels+y*STRIDE+23,20));
        if (i>=2) {
            cycle(a);
            cycle(idle);
            if (i==4) expect_problem("CHECK SKIPPED CARTRIDGES");
            if (i==5) expect_problem("ALL 20 GAME SLOTS FULL");
        }
        assert(opens==i+1 && !active && !stages && !commits);
        downloads_close();
    }
    puts("Catalog GET, UPDATE, LOCAL NEWER, INSTALLED, skipped and full library passed");
}

int main(int argc,char **argv) {
    struct playdate_network network={.http=&catalog_http};
    struct playdate_file file={.listfiles=list_files,.stat=stat_file,.mkdir=mkdir_file,.flush=flush_file,.open=open_file,.close=close_file,.write=write_file,
        .read=read_file,.unlink=remove_file,.rename=move_file};
    PlaydateAPI api={.network=&network,.file=&file};
    Input a={.a=1},b={.b=1},down={.vertical=1},idle={0};
    if (argc==4) {
        storage=argv[2];
        game=argv[3];
        if (!strcmp(argv[1],"--compare")) { compare_rows(&api); return 0; }
        int quota=!strcmp(argv[1],"--quota"),slots=!strcmp(argv[1],"--slots");
        int reuse=!strcmp(argv[1],"--reuse");
        int retry_grow=!strcmp(argv[1],"--retry-grow");
        grow=retry_grow || !strcmp(argv[1],"--grow");
        stat_error=!strcmp(argv[1],"--bad-stat");
        if (slots) arcade.count=SLOT_LIMIT;
        if (!strcmp(argv[1],"--failed-update")) mode=SHORT_PROOF;
        else if (!strcmp(argv[1],"--short-game")) mode=WRITE_FAIL;
        else assert(quota || slots || grow || stat_error || reuse || !strcmp(argv[1],"--revision"));
        open_picker(&api);
        cycle(a);
        for (int j=0;j<10;j++) cycle(idle);
        assert(!strcmp(downloads_name(),game));
        if (retry_grow) mode=TRUNCATE;
        cycle(a);
        for (int j=0;retry_grow && j<120;j++) cycle(idle);
        if (retry_grow) {
            assert(!active && opens==2 && scans==1 && !stages);
            mode=NORMAL;
            cycle(a); // One extra byte appeared while waiting to retry.
            assert(scans==2 && opens==2);
        }
        for (int j=0;j<120;j++) if (cycle(idle)) break;
        assert(!handle && !active && done==commits);
        if (quota || slots || grow || stat_error) {
            expect_problem(slots ? "ALL 20 GAME SLOTS FULL" :
                           stat_error ? "CANNOT CHECK GAME STORAGE" : "32 MIB GAME LIMIT");
            assert(opens==1+grow && !stages && !commits && !cleanup);
        } else {
            assert(opens==2 && commits==(mode==NORMAL) && cleanup==(mode!=NORMAL));
            assert(scans==2);
            if (reuse) assert(stages==1);
            if (mode!=NORMAL) expect_problem(mode==SHORT_PROOF ? "CANNOT WRITE RECEIPT" : "CANNOT WRITE GAME");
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
            assert(f && feed_evidence(&feed,wire,fread(wire,1,sizeof wire,f)));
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
            open_picker(&api);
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
    struct playdate_http incomplete=catalog_http;
    incomplete.read=NULL;
    network.http=&incomplete;
    open_picker(&api);
    cycle(a);
    expect_problem("NETWORK UNAVAILABLE");
    assert(cycle(b)==-1 && !opens);
    network.http=&catalog_http;
    for (mode=NO_CONNECTION;mode<=PEER_EOF;mode++) {
        open_picker(&api);
        cycle(a);
        for (int j=0;j<10;j++) cycle(idle);
        assert(!active && !stages && !commits);
        if (mode==PEER_EOF) {
            assert(cursor==size && !strcmp(downloads_name(),"skywire-1.crank"));
            assert(!cycle(b)); // List to picker.
        } else expect_problem(mode==NO_CONNECTION ? "CANNOT CONNECT" : "REQUEST FAILED");
        assert(cycle(b)==-1);
    }
    // A cached listing can point at a game removed by a newer publication.
    mode=NORMAL;
    open_picker(&api);
    cycle(a);
    for (int j=0;j<10;j++) cycle(idle);
    cycle(down);
    mode=STALE_GAME;
    cycle(a);
    for (int j=0;j<10;j++) cycle(idle);
    expect_problem("HTTP REQUEST FAILED");
    uint8_t hint[PIXELS_BYTES];
    canvas(hint,0);
    number(182,116,404,3,2,1);
    centered(146,"OPEN THE CATALOG AGAIN TO REFRESH",1,1);
    assert(!memcmp(hint+116*STRIDE,pixels+116*STRIDE,37*STRIDE));
    assert(!active && !stages && !commits);
    assert(!cycle(a) && choosing && cycle(b)==-1);
    for (int test=0;test<=BAD_INDEX+2;test++) {
        mode=test<=BAD_INDEX ? test : NORMAL;
        local=test==BAD_INDEX+1;
        has_file=test==BAD_INDEX+2;
        int previous=commits;
        open_picker(&api);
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
        if (mode==TRUNCATE) snapshot("build/retry.pbm");
        if (mode==DAMAGE) expect_problem("BAD GAME DOWNLOAD");
        if (mode==READ_FAIL) expect_problem("FILE VERIFICATION FAILED");
        if (mode==NO_RENAME) expect_problem("GAME RENAME FAILED");
        if (mode==PROOF_RENAME) {
            expect_problem("RECEIPT RENAME FAILED");
            uint8_t ref[PIXELS_BYTES];
            canvas(ref,0);
            centered(185,"D04",1,1);
            assert(!memcmp(ref+185*STRIDE,pixels+185*STRIDE,7*STRIDE));
        }
        if (has_file) expect_problem("GAME FILE ALREADY EXISTS");
        assert(!handle && !active && commits==previous+(mode==NORMAL && !has_file));
        downloads_close();
    }
    assert(done==2 && commits==2 && cleanup==5);
    open_picker(&api);
    mode=STALL;
    cycle(a); cycle(idle); assert(active);
    assert(cycle(b)==-1 && !active);
    // LAN and GitHub must reject damaged lists.
    local=1;
    mode=BAD_INDEX;
    open_picker(&api);
    cycle(down); cycle(a); cycle(a);
    for (int j=0;j<10;j++) cycle(idle);
    assert(!active && !memcmp(rejected,pixels,sizeof rejected) && commits==2);
    assert(cycle(b)==-1);
    printf("Catalog integration passed, %d connections, GitHub and LAN checks\n",opens);
}
