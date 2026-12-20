#include "download.h"
#include "ink.h"
#include <stdio.h>
#include <string.h>

#define REMOTE "raw.githubusercontent.com"
#define REMOTE_PATH "/billbong/CrankHub/catalog/feed/"
#define TEMP_FILE "Cartridges/.crankhub.part"

typedef enum { SOURCE, ADDRESS, ASK, CONNECT, TRANSFER, VERIFY_KEY, LIST, PROBLEM } Step;
static struct {
    const struct playdate_http *http;
    const struct playdate_file *file;
    Arcade *arcade;
    uint8_t *wire;
    Step step;
    int local, octet, row, package, done, status;
    unsigned began, used, limit;
    float last, turn;
    int tracking;
    const char *reason;
    char host[40], path[128];
    Feed feed;
    uint8_t evidence[FEED_MAX];
    unsigned evidence_size;
    HTTPConnection *conn;
} d;
static unsigned ip[4]={192,168,1,10};
static uintptr_t generation;

void downloads_close(void) {
    generation++;
    if (d.conn) {
        HTTPConnection *c=d.conn;
        d.conn=NULL;
        d.http->setRequestCompleteCallback(c,NULL);
        d.http->setConnectionClosedCallback(c,NULL);
        d.http->close(c);
        d.http->release(c);
    }
}

void downloads_open(PlaydateAPI *api,Arcade *arcade,uint8_t buffer[WIRE_MAX+1]) {
    downloads_close();
    memset(&d,0,sizeof d);
    d.http=api->network ? api->network->http : NULL;
    d.file=api->file;
    d.arcade=arcade;
    d.wire=buffer;
}

const char *downloads_name(void) {
    return d.feed.items[d.row].name;
}

static void fail(const char *reason) {
    downloads_close();
    d.step=PROBLEM;
    d.reason=reason;
}

static void access_reply(bool allowed,void *context) {
    if ((uintptr_t)context!=generation || d.step!=ASK) return;
    if (allowed) d.step=CONNECT;
    else fail("ACCESS DENIED");
}

static void finished(HTTPConnection *c) {
    if (d.conn==c) {
        int status=d.http->getResponseStatus(c);
        if (status>0) d.status=status;
        d.done=1;
    }
}

static void begin(int package,unsigned now) {
    if (!d.http) { fail("NETWORK UNAVAILABLE"); return; }
    d.package=package;
    d.began=now;
    d.done=d.status=d.used=0;
    d.limit=package ? ((d.feed.items[d.row].size+2)/3)*4+1 : FEED_MAX;
    if (d.local) {
        if (!(ip[0]==10 || (ip[0]==192 && ip[1]==168) ||
              (ip[0]==172 && ip[1]>=16 && ip[1]<=31))) {
            fail("USE A PRIVATE LAN IP");
            return;
        }
        snprintf(d.host,sizeof d.host,"%u.%u.%u.%u",ip[0],ip[1],ip[2],ip[3]);
    } else strcpy(d.host,REMOTE);
    snprintf(d.path,sizeof d.path,"%s%s.txt",d.local ? "/feed/" : REMOTE_PATH,
             package ? downloads_name() : "index");
    d.step=ASK;
    generation++;
    enum accessReply reply=d.http->requestAccess(d.host,d.local ? 8080 : 443,!d.local,
        "Download games from the selected CrankHub catalog",access_reply,(void *)generation);
    if (reply!=kAccessAsk) access_reply(reply==kAccessAllow,(void *)generation);
}

static void connect_http(unsigned now) {
    d.conn=d.http->newConnection(d.host,d.local ? 8080 : 443,!d.local);
    if (!d.conn) { fail("CANNOT CONNECT"); return; }
    d.http->setConnectTimeout(d.conn,22000);
    d.http->setReadTimeout(d.conn,8000);
    d.http->setReadBufferSize(d.conn,32768);
    d.http->setKeepAlive(d.conn,false);
    d.http->setRequestCompleteCallback(d.conn,finished);
    d.http->setConnectionClosedCallback(d.conn,finished);
    d.step=TRANSFER;
    d.began=now;
    if (d.http->get(d.conn,d.path,NULL,0)!=NET_OK) fail("REQUEST FAILED");
}

static int installed(const Listing *entry) {
    for (int i=0;i<d.arcade->count;i++) {
        const Cover *c=&d.arcade->covers[i];
        char file[NAME_BYTES];
        snprintf(file,sizeof file,"%s-%u.crank",c->id,c->revision);
        if (!strcmp(entry->name,file)) return 1;
    }
    return 0;
}

#define TEMP_PROOF "Evidence/.index.part"

// Reuse the transfer buffer for readback. The signed index stays independent.
static int stage(const char *path,const uint8_t *bytes,unsigned size) {
    SDFile *f=d.file->open(path,kFileWrite);
    if (!f) return 0;
    int ok=d.file->write(f,bytes,size)==(int)size && d.file->flush(f)>=0;
    if (d.file->close(f)!=0 || !ok) return 0;
    f=d.file->open(path,kFileReadData);
    if (!f) return 0;
    unsigned n=0;
    while (n<=size) {
        int got=d.file->read(f,d.wire+n,size+1-n);
        if (got<0) ok=0;
        if (got<=0) break;
        n+=(unsigned)got;
    }
    return d.file->close(f)==0 && ok && n==size;
}

// The cartridge rename makes the installation visible. An interrupted
// commit can leave evidence alone, which cannot authorize a game or save.
static int install(const Listing *item) {
    char path[64],proof[64];
    snprintf(path,sizeof path,"Cartridges/%s",item->name);
    snprintf(proof,sizeof proof,"Evidence/%s",item->name);
    FileStat st;
    if (d.file->stat(path,&st)==0) return 0;
    if (d.file->stat("Evidence",&st)==0 ? !st.isdir : d.file->mkdir("Evidence")!=0) return 0;
    if (stage(TEMP_FILE,d.wire,item->size) && feed_check(item,d.wire,item->size) &&
        stage(TEMP_PROOF,d.evidence,d.evidence_size) &&
        !memcmp(d.wire,d.evidence,d.evidence_size) && d.file->stat(path,&st)!=0 &&
        d.file->rename(TEMP_PROOF,proof)==0 && d.file->rename(TEMP_FILE,path)==0) return 1;
    d.file->unlink(TEMP_PROOF,0);
    d.file->unlink(TEMP_FILE,0);
    return 0;
}

static int poll_http(unsigned now) {
    if (now-d.began>45000) { fail("REQUEST TIMED OUT"); return 0; }
    HTTPConnection *c=d.conn;
    PDNetErr err=d.http->getError(c);
    if (err!=NET_OK && err!=NET_CONNECTION_CLOSED && err!=NET_BUSY && err!=NET_READ_BUSY) { fail("CHECK WIFI OR SERVER"); return 0; }
    int status=d.http->getResponseStatus(c);
    if (status>0) d.status=status;
    if (d.status && d.status!=200) { fail("HTTP REQUEST FAILED"); return 0; }
    size_t available=d.http->getBytesAvailable(c);
    if (available>d.limit-d.used) { fail("RESPONSE TOO LARGE"); return 0; }
    if (available) {
        unsigned n=available>2048 ? 2048 : (unsigned)available;
        int got=d.http->read(c,d.wire+d.used,n);
        if (got<=0 || got>(int)n) { fail("READ ERROR"); return 0; }
        d.used+=(unsigned)got;
        return 0;
    }
    if (!d.done && err!=NET_CONNECTION_CLOSED) return 0;
    downloads_close();
    if (d.status!=200 || !d.used) { fail("INCOMPLETE RESPONSE"); return 0; }
    if (!d.package) {
        if (!feed_parse(&d.feed,d.wire,d.used) || (!d.local && !d.feed.official)) {
            fail("CATALOG NOT VERIFIED");
            return 0;
        }
        memcpy(d.evidence,d.wire,d.used);
        d.evidence_size=d.used;
        d.row=0;
        for (int i=0;i<d.feed.count;i++) if (!installed(&d.feed.items[i])) { d.row=i; break; }
        d.step=d.feed.official ? LIST : VERIFY_KEY;
    } else {
        const Listing *item=&d.feed.items[d.row];
        if (!feed_unpack(item,d.wire,d.used)) fail("BAD GAME DOWNLOAD");
        else if (!install(item)) fail("CHECK STORAGE OR FILE");
        else return 1;
    }
    return 0;
}

static void menu_row(int y,const char *label,int active) {
    box(40,y,320,26,active);
    text(55,y+6,label,2,!active);
}

static void draw(uint8_t *pixels) {
    canvas(pixels,0);
    logo_text(119,10,"DOWNLOADS",3,1);
    line(15,41,385,41,1);
    const char *footer="B   LIBRARY";
    switch (d.step) {
    case SOURCE:
        menu_row(68,"GITHUB   /   HTTPS",!d.local);
        menu_row(103,"DOCKER   /   LAN",d.local);
        centered(156,"CHOOSE A CATALOG",1,1);
        footer="UP / DOWN    A  CONNECT    B  LIBRARY";
        break;
    case ADDRESS:
        centered(57,"DOCKER LAN   /   HTTP PORT 8080",1,1);
        for (int i=0;i<4;i++) {
            int u=49+i*78;
            if (i==d.octet) box(u,94,66,39,1);
            number(u+8,104,ip[i],3,3,i!=d.octet);
            if (i<3) box(u+71,122,4,4,1);
        }
        centered(160,"LEFT / RIGHT  FIELD    UP / DOWN OR CRANK  VALUE",1,1);
        footer="A  CONNECT    B  BACK";
        break;
    case PROBLEM:
        centered(84,d.reason,2,1);
        if (d.status>=300 && d.status<=599) number(182,116,d.status,3,2,1);
        footer="A  SOURCES    B  LIBRARY";
        break;
    case VERIFY_KEY:
        centered(58,"CUSTOM PUBLISHER",2,1);
        centered(101,d.feed.fingerprint,2,1);
        centered(146,"COMPARE WITH YOUR OFFLINE SIGNER",1,1);
        centered(162,"ACCEPT ONLY IF EVERY DIGIT MATCHES",1,1);
        footer="A  MATCHES    B  CANCEL";
        break;
    case LIST:
        for (int i=0;i<d.feed.count;i++) {
            int y=48+i*27,active=i==d.row;
            const Listing *item=&d.feed.items[i];
            menu_row(y,item->title,active);
            text(260,y+10,installed(item) ? "INSTALLED" : "GET",1,!active);
        }
        footer="UP / DOWN    A  INSTALL    B  BACK";
        break;
    default:
        centered(75,d.step==ASK ? "ALLOW ACCESS" : d.package ? "GETTING GAME" : "GETTING CATALOG",2,1);
        box(66,111,268,13,1); box(68,113,264,9,0);
        box(70,115,(int)(260*d.used/d.limit),5,1);
        number(145,151,d.used,5,2,1);
        text(215,157,"BYTES",1,1);
        footer="B  CANCEL";
        break;
    }
    line(15,215,385,215,1);
    centered(224,footer,1,1);
}

int downloads_frame(Input in,uint8_t *pixels) {
    if (in.b) {
        if (d.step==LIST || d.step==ADDRESS) d.step=SOURCE;
        else { downloads_close(); return -1; }
    } else switch (d.step) {
    case SOURCE:
        if (in.vertical) d.local^=1;
        if (in.a) {
            if (d.local) { d.step=ADDRESS; d.tracking=0; }
            else begin(0,in.ms);
        }
        break;
    case ADDRESS:
        d.octet=(d.octet+4+in.horizontal)%4;
        if (!d.tracking || in.docked || in.horizontal) d.turn=0;
        else {
            float delta=in.angle-d.last;
            if (delta>180) delta-=360;
            if (delta<-180) delta+=360;
            d.turn+=delta;
        }
        d.last=in.angle;
        d.tracking=!in.docked;
        int change=(int)(d.turn/4);
        d.turn-=4*change;
        ip[d.octet]=(ip[d.octet]+change-in.vertical)&255;
        if (in.a) begin(0,in.ms);
        break;
    case ASK: break;
    case CONNECT: connect_http(in.ms); break;
    case TRANSFER: if (poll_http(in.ms)) return 1; break;
    case VERIFY_KEY: if (in.a) d.step=LIST; break;
    case LIST:
        d.row=(d.row+d.feed.count+in.vertical)%d.feed.count;
        if (in.a && !installed(&d.feed.items[d.row])) {
            if (d.arcade->count>=SLOT_LIMIT || d.arcade->skipped) fail("CHECK LIBRARY SLOTS");
            else begin(1,in.ms);
        }
        break;
    case PROBLEM: if (in.a) d.step=SOURCE; break;
    }
    draw(pixels);
    return 0;
}
