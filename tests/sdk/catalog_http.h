// Mock HTTP for downloader tests and the packaged Linux Hub replay.
#include "feed.h"

static uint8_t payload[WIRE_MAX+1];
static const char *game="ricochet-1.crank",*feed_dir="feed";
static const char *archive_ref;
static int active,opens,local,mode;
static unsigned size,cursor;
static HTTPConnectionCallback *complete,*http_closed;
static AccessRequestCallback *grant;
static void *cookie;
enum { NORMAL, DENY, ASK, STALL, DAMAGE, TRUNCATE, WRITE_FAIL, READ_FAIL, NO_RENAME, PROOF_RENAME, SHORT_PROOF, NOT_FOUND, BAD_INDEX, PARTIAL };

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
static void release(HTTPConnection *c) { assert(c && active && !complete && !http_closed); active=0; }
static void close_http(HTTPConnection *c) { assert(c && active); }
static void setting(HTTPConnection *c,int n) { assert(c && n>0); }
static void keep(HTTPConnection *c,bool yes) { assert(c && !yes); }
static void set_complete(HTTPConnection *c,HTTPConnectionCallback *cb) { assert(c); complete=cb; }
static void set_closed(HTTPConnection *c,HTTPConnectionCallback *cb) { assert(c); http_closed=cb; }
static PDNetErr get(HTTPConnection *c,const char *path,const char *headers,size_t n) {
    assert(c && !n && !headers);
    const char *prefix=local ? "/feed/" : "/billbong/CrankHub/catalog/feed/";
    char archived[100];
    int prior=archive_ref && !strstr(path,FEED_INDEX);
    if (prior) {
        snprintf(archived,sizeof archived,"/billbong/CrankHub/%s/feed/",archive_ref);
        prefix=archived;
    }
    assert(!strncmp(path,prefix,strlen(prefix)));
    const char *name=path+strlen(prefix);
    int index=!strcmp(name,local ? LAN_INDEX : FEED_INDEX);
    char expected[64];
    snprintf(expected,sizeof expected,"%s.txt",game);
    assert(index || !strcmp(name,expected));
    char filename[4096];
    int len=snprintf(filename,sizeof filename,"%s/%s%s",feed_dir,prior ? "../archive/" : "",name);
    assert(len>0 && (size_t)len<sizeof filename);
    FILE *f=fopen(filename,"rb");
    assert(f);
    size=(unsigned)fread(payload,1,sizeof payload,f);
    assert(feof(f) && fclose(f)==0);
    if ((mode==DAMAGE && !index) || (mode==BAD_INDEX && index)) payload[210]^=1;
    if (mode==TRUNCATE && !index) size--;
    cursor=0;
    if (mode!=STALL && mode!=PARTIAL) complete(c);
    return NET_OK;
}
static int status(HTTPConnection *c) { assert(c); return mode==NOT_FOUND ? 404 : 200; }
static PDNetErr error(HTTPConnection *c) { assert(c); return NET_OK; }
static size_t available(HTTPConnection *c) { assert(c); return mode==STALL || (mode==PARTIAL && cursor) ? 0 : size-cursor; }
static int read_http(HTTPConnection *c,void *p,unsigned n) {
    assert(c && n<=size-cursor);
    if (n>241) n=241;
    memcpy(p,payload+cursor,n); cursor+=n;
    return (int)n;
}

static struct playdate_http catalog_http={.requestAccess=request,.newConnection=connection,.release=release,
        .setConnectTimeout=setting,.setReadTimeout=setting,.setReadBufferSize=setting,
        .setKeepAlive=keep,.setRequestCompleteCallback=set_complete,.setConnectionClosedCallback=set_closed,
        .get=get,.getResponseStatus=status,.getError=error,.getBytesAvailable=available,.read=read_http,.close=close_http};
