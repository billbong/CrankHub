#include "download.h"
#include "receipt.h"
#include "ink.h"
#include <stdio.h>
#include <string.h>

#define REMOTE "raw.githubusercontent.com"
#define REMOTE_PATH "/billbong/CrankHub/catalog/feed/"
#define TEMP_FILE "Cartridges/.crankhub.part"

typedef enum { START, ADDRESS, ASK, CONNECT, TRANSFER, VERIFY, NOTICE, LIST, NEXT, RETRY, PROBLEM } Step;
typedef struct {
    unsigned offered,latest;
    int blocked,fallback;
    const char *local_title;
} Offer;

_Static_assert(FEED_LIMIT<=32,"Selection must fit in the row mask");

static struct {
    const struct playdate_http *http;
    const struct playdate_file *file;
    Arcade *arcade;
    uint8_t *wire;
    Step step;
    int local, octet, row, package, status;
    volatile int done, closed;
    unsigned began, used, limit;
    uint32_t marked;
    int anchor,total,completed;
    float last, turn;
    int tracking;
    const char *reason,*code;
    char host[40], path[128];
    Feed feed;
    Offer offers[FEED_LIMIT];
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
        if (!d.closed) d.http->close(c);
        d.http->release(c);
    }
}

void downloads_open(PlaydateAPI *api,Arcade *arcade,uint8_t buffer[WIRE_MAX+1]) {
    // Called only on source confirmation. Every transfer is closed before
    // returning to the library. Reuse storage without clearing a 17 KiB block.
    // The parser replaces the feed, then fills every visible offer. Evidence
    // is valid only up to the length set after a successful index check.
    d.step=START;
    d.local=arcade->option;
    d.row=d.octet=d.tracking=d.package=d.done=d.closed=d.status=0;
    d.evidence_size=d.used=d.limit=0;
    d.marked=0;
    d.anchor=d.total=d.completed=0;
    d.reason=d.code=NULL;
    d.http=api->network ? api->network->http : NULL;
    d.file=api->file;
    d.arcade=arcade;
    d.wire=buffer;
}

const char *downloads_name(void) {
    return d.feed.items[d.row].name;
}

int downloads_verified(const uint8_t *bytes,size_t size) {
    return feed_check(&d.feed.items[d.row],bytes,size);
}

static void fail(const char *code,const char *reason) {
    d.code=code;
    downloads_close();
    d.step=PROBLEM;
    d.reason=reason;
}

static void interrupted(const char *code,const char *reason) {
    fail(code,reason);
    if (d.package) d.step=RETRY;
}

static void access_reply(bool allowed,void *context) {
    if ((uintptr_t)context!=generation || d.step!=ASK) return;
    if (allowed) d.step=CONNECT;
    else fail("N01","ACCESS DENIED");
}

// SDK callbacks can run inside get() or read(). Only record events here.
// Drain buffered bytes and release the connection from the update loop.
static void finished(HTTPConnection *c) {
    if (c && c==d.conn) d.done=1;
}

static void closed(HTTPConnection *c) {
    if (c && c==d.conn) d.closed=1;
}

static void begin(int package,unsigned now) {
    const struct playdate_http *h=d.http;
    if (!h || !h->requestAccess || !h->newConnection || !h->get || !h->getError ||
        !h->getResponseStatus || !h->getBytesAvailable || !h->read || !h->close ||
        !h->release || !h->setRequestCompleteCallback || !h->setConnectionClosedCallback) {
        fail("N02","NETWORK UNAVAILABLE");
        return;
    }
    d.package=package;
    d.began=now;
    d.done=d.closed=d.status=d.used=0;
    d.limit=package ? ((d.feed.items[d.row].size+2)/3)*4+1 : FEED_MAX;
    if (d.local) {
        if (!(ip[0]==10 || (ip[0]==192 && ip[1]==168) ||
              (ip[0]==172 && ip[1]>=16 && ip[1]<=31))) {
            fail("N03","USE A PRIVATE LAN IP");
            return;
        }
        snprintf(d.host,sizeof d.host,"%u.%u.%u.%u",ip[0],ip[1],ip[2],ip[3]);
    } else strcpy(d.host,REMOTE);
    const char *ref=package ? d.feed.items[d.row].ref : NULL;
    if (package && !d.local && *ref)
        snprintf(d.path,sizeof d.path,"/billbong/CrankHub/%s/feed/%s.txt",ref,downloads_name());
    else snprintf(d.path,sizeof d.path,"%s%s%s",d.local ? "/feed/" : REMOTE_PATH,
             package ? downloads_name() : (d.local ? LAN_INDEX : FEED_INDEX),package ? ".txt" : "");
    d.step=ASK;
    generation++;
    enum accessReply reply=d.http->requestAccess(d.host,d.local ? 8080 : 443,!d.local,
        "Download games from the selected CrankHub catalog",access_reply,(void *)generation);
    if (reply!=kAccessAsk) access_reply(reply==kAccessAllow,(void *)generation);
}

static void connect_http(unsigned now) {
    d.conn=d.http->newConnection(d.host,d.local ? 8080 : 443,!d.local);
    if (!d.conn) { interrupted("N04","CANNOT CONNECT"); return; }
    if (d.http->setConnectTimeout) d.http->setConnectTimeout(d.conn,22000);
    if (d.http->setReadTimeout) d.http->setReadTimeout(d.conn,8000);
    if (d.http->setKeepAlive) d.http->setKeepAlive(d.conn,false);
    d.http->setRequestCompleteCallback(d.conn,finished);
    d.http->setConnectionClosedCallback(d.conn,closed);
    d.step=TRANSFER;
    d.began=now;
    if (d.http->get(d.conn,d.path,NULL,0)!=NET_OK) interrupted("N05","REQUEST FAILED");
}

// The feed parser has already checked the canonical id-revision.crank
// spelling. This comparison describes local files, never publisher trust.
static Offer compare_offer(const Listing *entry) {
    const char *dash=strchr(entry->name,'-');
    size_t len=(size_t)(dash-entry->name);
    Offer o={.blocked=entry->runtime>HUB_RUNTIME,.fallback=entry->ref[0]!=0};
    for (const char *p=dash+1;*p!='.';p++) o.offered=o.offered*10+(*p-'0');
    for (int i=0;i<d.arcade->count;i++) {
        const Cover *c=&d.arcade->covers[i];
        if (strlen(c->id)!=len || memcmp(entry->name,c->id,len)) continue;
        if (c->revision>o.latest) {
            o.latest=c->revision;
            o.local_title=c->title;
        }
    }
    return o;
}

static uint32_t bit(int row) { return UINT32_C(1)<<row; }

static uint32_t eligible(void) {
    uint32_t mask=0;
    for (int i=0;i<d.feed.count;i++) {
        Offer o=d.offers[i];
        if (!o.blocked && o.offered>o.latest) mask|=bit(i);
    }
    return mask;
}

static int selected_count(void) {
    int count=0;
    for (int i=0;i<d.feed.count;i++) if (d.marked&bit(i)) count++;
    return count;
}

static const char *offer_label(Offer o) {
    if (o.blocked) return "NEW HUB";
    if (o.latest==o.offered) return "INSTALLED";
    if (!o.latest) return "GET";
    return o.offered>o.latest ? "UPDATE" : "LOCAL NEWER";
}

#define TEMP_PROOF "Evidence/.index.part"

// Account for logical file bytes, including hidden parts and nested assets.
// Staging overwrites each part in place and rename adds no second payload.
enum { CONTENT_LIMIT=32*1024*1024 };
typedef struct {
    const struct playdate_file *file;
    char path[256];
    unsigned remaining,part,proof,depth;
    const char *error;
} Budget;

static const char limit_error[]="32 MIB GAME LIMIT";
static const char slots_error[]="ALL 20 GAME SLOTS FULL";
static const char game_error[]="CANNOT WRITE GAME";
static const char proof_error[]="CANNOT WRITE RECEIPT";
static const char verify_error[]="FILE VERIFICATION FAILED";
static const char conflict_error[]="GAME FILE ALREADY EXISTS";
static const char scan_error[]="CANNOT CHECK GAME STORAGE";

static void count_file(const char *name,void *context) {
    Budget *b=context;
    if (b->error) return;
    size_t prefix=strlen(b->path),n=strlen(name);
    if (n && name[n-1]=='/') n--;
    if (!n || n>=sizeof b->path-prefix-1 || memchr(name,'/',n) ||
        (name[0]=='.' && (n==1 || (n==2 && name[1]=='.')))) {
        b->error=scan_error;
        return;
    }
    b->path[prefix]='/';
    memcpy(b->path+prefix+1,name,n);
    b->path[prefix+1+n]=0;
    FileStat st;
    if (b->file->stat(b->path,&st)!=0) b->error=scan_error;
    else if (st.isdir) {
        b->depth++;
        if (b->depth>8 || b->file->listfiles(b->path,count_file,b,1)!=0) b->error=scan_error;
        b->depth--;
    } else if (!strcmp(b->path,TEMP_FILE)) b->part=st.size;
    else if (st.size>b->remaining) b->error=limit_error;
    else b->remaining-=st.size;
    b->path[prefix]=0;
}

static void count_proof(const char *name,void *context) {
    Budget *b=context;
    if (strcmp(name,".index.part")) return;
    FileStat st;
    if (b->file->stat(TEMP_PROOF,&st)!=0 || st.isdir) b->error=scan_error;
    else b->proof=st.size;
}

static void inventory(Budget *b,const struct playdate_file *file,int staging) {
    *b=(Budget){.file=file,.path="Cartridges",.remaining=CONTENT_LIMIT};
    FileStat st;
    if (!file || !file->stat || !file->listfiles ||
        file->listfiles(b->path,count_file,b,1)!=0) b->error=scan_error;
    if (!b->error && (staging || file->stat("Evidence",&st)==0) &&
        file->listfiles("Evidence",count_proof,b,1)!=0) b->error=scan_error;
}

void downloads_usage(const struct playdate_file *file,Arcade *arcade) {
    Budget b;
    inventory(&b,file,0);
    char amount[12];
    if (b.error==scan_error) {
        strcpy(amount,"UNKNOWN");
        strcpy(arcade->available,"FREE SPACE UNKNOWN");
    } else {
        int over=b.error || b.part>b.remaining || b.proof>b.remaining-b.part;
        unsigned left=over ? 0 : b.remaining-b.part-b.proof;
        unsigned used=CONTENT_LIMIT-left;
        if (over) strcpy(amount,">32 MIB");
        else if (used && used<1024) strcpy(amount,"<1 KIB");
        else snprintf(amount,sizeof amount,"%u KIB",used/1024);
        if (left<1024) snprintf(arcade->available,sizeof arcade->available,"%u BYTES FREE",left);
        else snprintf(arcade->available,sizeof arcade->available,"%u KIB FREE",left/1024);
    }
    snprintf(arcade->usage,sizeof arcade->usage,"GAMES %s / 32 MIB    SLOTS %d / %d",
             amount,arcade->count,SLOT_LIMIT);
}

// A removed game or an interrupted install can leave a valid receipt.
// The rest of the catalog may have changed since it was downloaded.
static int retained(const char *path,const Listing *item) {
    FileStat st;
    if (d.file->stat(path,&st)!=0 || st.isdir || st.size>FEED_MAX) return 0;
    Receipt r;
    int n=pd_receipt(d.file,item->name,&r);
    return n>0 && (unsigned)n==st.size && !memcmp(r.publisher,d.evidence,64) &&
           (!r.item.runtime || r.item.runtime==item->runtime) && r.item.size==item->size &&
           !strcmp(r.item.title,item->title) && !memcmp(r.item.digest,item->digest,sizeof item->digest);
}

static int fits(const Listing *item,const char *proof,int *reuse) {
    Budget b;
    inventory(&b,d.file,reuse!=NULL);
    // An old part still coexists with the incoming game. Charge a new
    // temporary receipt only if the existing one cannot be reused.
    unsigned peak=b.part>item->size ? b.part : item->size;
    if (!b.error && (peak>b.remaining || b.proof>b.remaining-peak)) b.error=limit_error;
    if (!b.error) {
        int tight=d.evidence_size>b.remaining-item->size;
        // At preflight only read a receipt if it could change the decision.
        // Always check again before staging, after the transfer.
        int valid=(reuse || tight) && retained(proof,item);
        if (tight && !valid) b.error=limit_error;
        if (reuse) *reuse=valid;
    }
    if (b.error) fail(b.error==limit_error ? "D11" : "D12",b.error);
    return !b.error;
}

static int stage(const char *path,const uint8_t *bytes,unsigned size) {
    SDFile *f=d.file->open(path,kFileWrite);
    if (!f) return 0;
    int ok=d.file->write(f,bytes,size)==(int)size && d.file->flush(f)>=0;
    return d.file->close(f)==0 && ok;
}

// The cartridge rename makes the installation visible. Avoid renaming
// over a matching receipt, which can fail on device even with free space.
static int install(const Listing *item) {
    char path[64],proof[64];
    snprintf(path,sizeof path,"Cartridges/%s",item->name);
    snprintf(proof,sizeof proof,"Evidence/%s",item->name);
    FileStat st;
    if (d.file->stat(path,&st)==0) { fail("D06",conflict_error); return 0; }
    if (d.file->stat("Evidence",&st)==0 ? !st.isdir : d.file->mkdir("Evidence")!=0) {
        fail("D08",proof_error);
        return 0;
    }
    int reuse=0;
    if (!fits(item,proof,&reuse)) return 0;
    // Reuse the transfer buffer for readback. The catalog stays independent.
    if (!stage(TEMP_FILE,d.wire,item->size)) fail("D07",game_error);
    else if (pd_read_data(d.file,TEMP_FILE,d.wire,item->size)!=(int)item->size ||
             !feed_check(item,d.wire,item->size)) fail("D09",verify_error);
    else if (!reuse && !stage(TEMP_PROOF,d.evidence,d.evidence_size)) fail("D08",proof_error);
    else if (!reuse && (pd_read_data(d.file,TEMP_PROOF,d.wire,d.evidence_size)!=(int)d.evidence_size ||
                        memcmp(d.wire,d.evidence,d.evidence_size))) fail("D09",verify_error);
    else if (d.file->stat(path,&st)==0) fail("D06",conflict_error);
    else if (!reuse && d.file->rename(TEMP_PROOF,proof)!=0) fail("D04","RECEIPT RENAME FAILED");
    else if (d.file->rename(TEMP_FILE,path)!=0) fail("D05","GAME RENAME FAILED");
    else return 1;
    if (!reuse) d.file->unlink(TEMP_PROOF,0);
    d.file->unlink(TEMP_FILE,0);
    return 0;
}

static void poll_http(unsigned now) {
    if (now-d.began>45000) { interrupted("N06","REQUEST TIMED OUT"); return; }
    HTTPConnection *c=d.conn;
    PDNetErr err=d.http->getError(c);
    // Firmware can report a failed HTTP response as a network error, even
    // when the response has no body. Keep its status and the 404 refresh hint.
    if (err==NET_ERROR_RESPONSE) {
        d.status=d.http->getResponseStatus(c);
        if (d.status>=300 && d.status<=599) { fail("N08","HTTP REQUEST FAILED"); return; }
    }
    if (err!=NET_OK && err!=NET_CONNECTION_CLOSED && err!=NET_BUSY && err!=NET_READ_BUSY) {
        interrupted("N07","CHECK WIFI OR SERVER");
        return;
    }
    if (err==NET_CONNECTION_CLOSED) d.closed=1;
    // A completion arriving during the availability query needs another poll.
    int ended=d.done || d.closed;
    size_t available=d.http->getBytesAvailable(c);
    if (!d.status && (available || ended)) {
        int status=d.http->getResponseStatus(c);
        if (status>0) d.status=status;
    }
    if (d.status && d.status!=200) { fail("N08","HTTP REQUEST FAILED"); return; }
    if (available>d.limit-d.used) { fail("N09","RESPONSE TOO LARGE"); return; }
    if (available) {
        // Short reads can leave the next destination at an odd address.
        static _Alignas(4) uint8_t chunk[2048];
        unsigned n=available>sizeof chunk ? sizeof chunk : (unsigned)available;
        int got=d.http->read(c,chunk,n);
        if (got<=0 || got>(int)n) { interrupted("N10","READ ERROR"); return; }
        memcpy(d.wire+d.used,chunk,(unsigned)got);
        d.used+=(unsigned)got;
        return;
    }
    if (!ended) return;
    downloads_close();
    if (d.status!=200 || !d.used || (d.package && d.used<d.limit)) { interrupted("N11","INCOMPLETE RESPONSE"); return; }
    d.step=VERIFY;
}

static int verify_response(void) {
    if (!d.package) {
        if (!(d.local ? feed_parse : feed_github)(&d.feed,d.wire,d.used)) {
            fail("D01","CATALOG NOT VERIFIED");
            return 0;
        }
        memcpy(d.evidence,d.wire,d.used);
        d.evidence_size=d.used;
        d.row=0;
        d.step=LIST;
        for (int i=d.feed.count-1;i>=0;i--) {
            Offer o=d.offers[i]=compare_offer(&d.feed.items[i]);
            if (!o.blocked && o.offered>o.latest) d.row=i;
            if (o.blocked || o.fallback) d.step=NOTICE;
        }
    } else {
        const Listing *item=&d.feed.items[d.row];
        if (!feed_unpack(item,d.wire,d.used)) fail("D02","BAD GAME DOWNLOAD");
        else if (install(item)) return 1;
    }
    return 0;
}

static void start_game(unsigned now) {
    Offer o=d.offers[d.row];
    if (o.blocked) { d.step=NOTICE; return; }
    if (o.offered<=o.latest) return;
    if (!o.latest && d.arcade->count>=SLOT_LIMIT) fail("D10",slots_error);
    else if (d.arcade->skipped) fail("D03","CHECK SKIPPED CARTRIDGES");
    else {
        char proof[64];
        snprintf(proof,sizeof proof,"Evidence/%s",downloads_name());
        if (fits(&d.feed.items[d.row],proof,NULL)) begin(1,now);
    }
}

static void start_next(unsigned now) {
    for (int i=0;i<d.feed.count;i++) if (d.marked&bit(i)) {
        d.row=i;
        start_game(now);
        return;
    }
    d.step=LIST;
}

static const char capacity_error[]="NOT ENOUGH FREE SLOTS";

static void start_selection(unsigned now) {
    d.anchor=d.row;
    d.completed=0;
    d.total=selected_count();
    if (!d.total) {
        d.total=1;
        start_game(now);
        return;
    }
    int slots=SLOT_LIMIT-d.arcade->count;
    for (int i=0;i<d.feed.count;i++) {
        if ((d.marked&bit(i)) && !d.offers[i].latest && --slots<0) {
            fail("D10",capacity_error);
            return;
        }
    }
    start_next(now);
}

static void draw(uint8_t *pixels) {
    canvas(pixels,0);
    logo_text(119,10,"DOWNLOADS",3,1);
    line(15,41,385,41,1);
    const char *footer="B   LIBRARY";
    switch (d.step) {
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
    case NOTICE:
        centered(63,"NEWER GAMES AVAILABLE",2,1);
        centered(102,"SIDELOAD THE LATEST CRANKHUB",2,1);
        centered(137,"GITHUB / BILLBONG / CRANKHUB / RELEASES",1,1);
        centered(166,"YOU CAN KEEP PLAYING THIS VERSION",1,1);
        footer="A / B   CONTINUE TO CATALOG";
        break;
    case RETRY: {
        char label[32];
        snprintf(label,sizeof label,"%s R%04u",d.feed.items[d.row].title,d.offers[d.row].offered);
        centered(71,label,2,1);
        centered(110,d.reason,2,1);
        centered(153,"RETRY FROM THE START",1,1);
        footer="A  RETRY    B  LIST";
        break;
    }
    case PROBLEM:
        centered(84,d.reason,2,1);
        if (d.reason==limit_error) {
            centered(119,"FREE SPACE IN LIBRARY OR VIA DATA DISK",1,1);
            centered(138,"SAVES DO NOT COUNT",1,1);
        } else if (d.reason==scan_error) centered(119,"CHECK CARTRIDGES AND EVIDENCE",1,1);
        else if (d.reason==slots_error || d.reason==capacity_error)
            centered(119,"SELECT FEWER GAMES OR FREE SLOTS IN OPTIONS",1,1);
        else if (d.reason==conflict_error) centered(119,"CHECK CARTRIDGES IN DATA DISK MODE",1,1);
        else if (d.reason==game_error || d.reason==proof_error)
            centered(119,"CHECK DISK SPACE AND RETRY",1,1);
        else if (d.status>=300 && d.status<=599) {
            number(182,116,d.status,3,2,1);
            if (d.status==404) centered(146,"OPEN THE CATALOG AGAIN TO REFRESH",1,1);
        }
        footer=d.evidence_size ? "A  SOURCES    B  LIST" : "A  SOURCES    B  LIBRARY";
        break;
    case LIST: {
        enum { PAGE_ROWS=6 };
        int first=d.row/PAGE_ROWS*PAGE_ROWS;
        uint32_t available=eligible();
        if (d.marked) {
            text(16,12,"MARKED",1,1);
            number(26,23,selected_count(),2,1,1);
        } else if (d.completed) {
            text(16,12,"SAVED",1,1);
            number(24,23,d.completed,2,1,1);
        }
        if (d.feed.count>PAGE_ROWS) {
            number(321,20,first/PAGE_ROWS+1,1,1,1);
            text(331,20,"/",1,1);
            number(341,20,(d.feed.count+PAGE_ROWS-1)/PAGE_ROWS,1,1,1);
        }
        for (int i=first;i<d.feed.count && i<first+PAGE_ROWS;i++) {
            int y=47+(i-first)*25,active=i==d.row;
            Offer o=d.offers[i];
            box(40,y,320,23,active);
            if (available&bit(i)) {
                box(20,y+5,13,13,1);
                box(22,y+7,9,9,0);
                if (d.marked&bit(i)) {
                    line(23,y+11,26,y+14,1);
                    line(26,y+14,30,y+8,1);
                }
            }
            text(53,y+4,o.offered<o.latest ? o.local_title : d.feed.items[i].title,2,!active);
            text(190,y+8,"R",1,!active);
            number(196,y+8,o.offered<o.latest ? o.latest : o.offered,4,1,!active);
            text(260,y+8,offer_label(o),1,!active);
        }
        {
            Offer o=d.offers[d.row];
            if (o.blocked) centered(201,"SIDELOAD LATEST CRANKHUB TO PLAY",1,1);
            else if (o.fallback) centered(201,"HIGHEST COMPATIBLE VERSION / NEWER ON LATEST HUB",1,1);
            else if (o.latest) {
                char detail[56];
                const char *hint=o.offered==o.latest ? "IN LIBRARY" : o.offered<o.latest ?
                    "NEWER THAN CATALOG" : "REPLACE OLD COPIES / KEEP SAVE";
                snprintf(detail,sizeof detail,"LOCAL R%04u   %s",o.latest,hint);
                centered(201,detail,1,1);
            } else centered(201,"NEW GAME / USES ONE SLOT",1,1);
            if (d.marked)
                footer=d.marked==available ? "LEFT MARK   RIGHT CLEAR   A LOAD MARKED   B BACK" :
                                              "LEFT MARK   RIGHT ALL   A LOAD MARKED   B BACK";
            else if (!available) footer=o.blocked ? "A UPDATE INFO    B BACK" : "UP / DOWN    B BACK";
            else if (o.blocked) footer="RIGHT ALL   A UPDATE INFO   B BACK";
            else if (o.offered<=o.latest) footer="UP / DOWN   RIGHT ALL   B BACK";
            else footer=o.latest ? "LEFT MARK   RIGHT ALL   A UPDATE   B BACK" :
                                   "LEFT MARK   RIGHT ALL   A INSTALL   B BACK";
        }
        break;
    }
    case NEXT:
        centered(95,"GAME INSTALLED",2,1);
        footer="B  STOP";
        break;
    default:
        centered(75,d.step==ASK ? "ALLOW ACCESS" : d.step==CONNECT ? "CONNECTING" :
            d.step==VERIFY ? (d.package ? "CHECKING GAME" : "CHECKING CATALOG") :
            d.package ? "GETTING GAME" : "GETTING CATALOG",2,1);
        box(66,111,268,13,1); box(68,113,264,9,0);
        box(70,115,(int)(260*d.used/d.limit),5,1);
        number(145,151,d.used,5,2,1);
        text(215,157,"BYTES",1,1);
        footer="B  CANCEL";
        break;
    }
    if (d.total && (d.package || d.step==NEXT) && d.step!=LIST) {
        char item[40];
        snprintf(item,sizeof item,"%d / %d    %s",d.completed+(d.step!=NEXT),
                 d.total,d.feed.items[d.row].title);
        centered(50,item,1,1);
    }
    if (d.step==PROBLEM || d.step==RETRY) centered(185,d.code,1,1);
    line(15,215,385,215,1);
    centered(224,footer,1,1);
}

// Keep the verified index and its evidence. Discovery can reorder every
// cabinet, so refresh all offers before examining the next selected row.
void downloads_installed(uint8_t *pixels) {
    d.marked&=~bit(d.row);
    d.completed++;
    for (int i=0;i<d.feed.count;i++)
        d.offers[i]=compare_offer(&d.feed.items[i]);
    d.marked&=eligible();
    d.package=0;
    d.step=d.marked ? NEXT : LIST;
    if (d.step==LIST) d.row=d.anchor;
    draw(pixels);
}

int downloads_frame(Input in,uint8_t *pixels) {
    if (d.step==NOTICE && (in.a || in.b)) d.step=LIST;
    else if (in.b) {
        if (d.step==LIST || d.step==ADDRESS) return CHOOSE_SOURCE;
        downloads_close();
        if (!d.evidence_size) return -1;
        // Keep unprocessed marks and let the player amend or resume the batch.
        d.step=LIST;
        d.package=d.total=d.completed=0;
    } else switch (d.step) {
    case START:
        if (d.local) d.step=ADDRESS;
        else begin(0,in.ms);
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
    case NOTICE: case ASK: break;
    case CONNECT: connect_http(in.ms); break;
    case TRANSFER: poll_http(in.ms); break;
    case VERIFY: if (verify_response()) return 1; break;
    case LIST:
        d.row=(d.row+d.feed.count+in.vertical)%d.feed.count;
        if (in.horizontal<0) d.marked^=eligible()&bit(d.row);
        else if (in.horizontal>0) {
            uint32_t all=eligible();
            d.marked=d.marked==all ? 0 : all;
        } else if (in.a) start_selection(in.ms);
        break;
    case NEXT: start_next(in.ms); break;
    case RETRY: if (in.a) start_game(in.ms); break;
    case PROBLEM: if (in.a) return CHOOSE_SOURCE; break;
    }
    draw(pixels);
    return 0;
}
