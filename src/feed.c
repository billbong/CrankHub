#include "feed.h"
#include "monocypher-ed25519.h"
#include <string.h>

// Frozen LAN snapshot and older installation receipts.
static const uint8_t catalogs[][64]={
#ifdef TEST_CATALOGS
#include "test_catalogs.inc"
#else
#include "feed_pins.inc"
#endif
};

// Offline evidence only. Public snapshots 611f659 and 18ef37c.
static const uint8_t legacy[][64]={
    {238,244,80,108,100,216,71,11,113,160,188,67,151,89,214,36,192,199,89,40,140,220,175,8,25,185,88,199,62,22,171,155,125,196,156,95,2,140,24,32,110,186,85,46,47,16,67,206,88,252,132,31,168,152,203,154,186,215,222,189,135,195,50,95},
    {77,85,149,44,189,189,105,146,255,20,201,6,35,143,184,72,230,233,155,123,47,22,189,134,6,107,150,126,82,73,147,187,199,191,85,160,198,153,74,80,85,37,91,223,67,207,50,76,220,48,220,190,4,110,122,55,197,18,23,191,70,166,34,129},
};

static int nibble(uint8_t c) {
    if (c>='a' && c<='f') return c-'a'+10;
    if (c>='0' && c<='9') return c-'0';
    return -1;
}

static int unhex(uint8_t *out,const uint8_t *s,size_t n) {
    for (size_t i=0;i<n;i++) {
        int a=nibble(*s++), b=nibble(*s++);
        if (a<0 || b<0) return 0;
        out[i]=(uint8_t)(a*16+b);
    }
    return 1;
}

static int field(char *dst,size_t cap,const uint8_t **start,const uint8_t *end) {
    const uint8_t *p=*start;
    const uint8_t *stop=memchr(p,'|',(size_t)(end-p));
    if (!stop || stop==p || (size_t)(stop-p)>=cap) return 0;
    memcpy(dst,p,(size_t)(stop-p));
    dst[stop-p]=0;
    *start=stop+1;
    return 1;
}

enum Source { LAN, GITHUB, RECEIPT };

// HTTPS authenticates the GitHub origin. The final checksum detects incomplete
// responses and damaged offline receipts. The namespace survives catalog edits.
static int parse(Feed *out,const uint8_t *wire,size_t size,enum Source source,const char *wanted) {
    memset(out,0,sizeof *out);
    static const char signature[] =
        "5fcd3034e9781f5fef76587aaefdfa6b114c294741f32ea168631308700b2a4c\nCRANKDEV";
    enum { VERSION=sizeof signature-1, HEADER=VERSION+2 };
    if (size<=HEADER || size>FEED_MAX || memchr(wire,0,size) || wire[64]!='\n') return 0;
    uint8_t hash[64],expected[64];
    int known=!memcmp(wire,signature,VERSION) && wire[VERSION+1]=='\n';
    int modern=known && wire[VERSION]=='3';
    int live=modern || (known && wire[VERSION]=='2');
    if (source==GITHUB && !modern) return 0;
    if (live) {
        if (source==LAN || size<=HEADER+129 || wire[size-1]!='\n') return 0;
        size-=129;
        if (!unhex(expected,wire+size,64)) return 0;
    }
    crypto_sha512(hash,wire,size);
    const uint8_t *p=NULL,*end=wire+size;
    if (live) {
        if (memcmp(hash,expected,64)) return 0;
        p=wire+HEADER;
    } else for (size_t i=0;i<sizeof catalogs/sizeof *catalogs;i++)
        if (!memcmp(hash,catalogs[i],64) && !memcmp(wire+65,"CRANKDEV1\n",10)) p=wire+HEADER;
    if (source==RECEIPT && !live && size>204)
        for (size_t i=0;i<sizeof legacy/sizeof *legacy;i++)
            if (!memcmp(hash,legacy[i],64)) p=wire+204;
    if (!p) return 0;
    unsigned previous_level=0,previous_revision=0;
    while (p<end) {
        Listing row={0};
        if (modern) {
            if (end-p<4 || p[0]<'1' || p[0]>'9' || p[1]!='|') return 0;
            row.runtime=p[0]-'0';
            p+=2;
            if (p[0]=='-' && p[1]=='|') p+=2;
            else {
                if (!field(row.ref,sizeof row.ref,&p,end) || strlen(row.ref)!=40) return 0;
                for (int i=0;i<40;i++) if (nibble(row.ref[i])<0) return 0;
            }
        }
        char bytes[6];
        if (!field(row.name,sizeof row.name,&p,end) || !package_name(row.name)
            || !field(row.title,sizeof row.title,&p,end) || !field(bytes,sizeof bytes,&p,end)) return 0;
        for (const char *q=row.title;*q;q++) if (*q<'A' || *q>'Z') return 0;
        for (const char *q=bytes;*q;q++) {
            if (*q<'0' || *q>'9') return 0;
            row.size=row.size*10+(*q-'0');
        }
        if (row.size<=132 || row.size>PACKAGE_LIMIT || end-p<129 || p[128]!='\n'
            || !unhex(row.digest,p,64)) return 0;
        p+=129;
        const char *dash=strchr(row.name,'-');
        size_t prefix=(size_t)(dash-row.name)+1;
        unsigned revision=0;
        for (const char *q=dash+1;*q!='.';q++) revision=revision*10+(*q-'0');
        if (row.ref[0]) {
            // Pointers immediately follow their tip in descending order.
            if (!out->count || row.runtime>=previous_level || revision>=previous_revision) return 0;
            Listing *chosen=&out->items[out->count-1];
            if (strncmp(chosen->name,row.name,prefix)) return 0;
            // Receipts must still resolve a former fallback after a Hub upgrade.
            if (wanted ? !strcmp(row.name,wanted) :
                chosen->runtime>HUB_RUNTIME && row.runtime<=HUB_RUNTIME) *chosen=row;
        } else {
            if (out->count>=FEED_LIMIT) return 0;
            for (int i=0;i<out->count;i++) {
                const char *other=out->items[i].name;
                if (!strcmp(row.name,other) || ((modern || source!=RECEIPT) &&
                    !strncmp(row.name,other,prefix))) return 0;
            }
            out->items[out->count++]=row;
        }
        previous_level=row.runtime;
        previous_revision=revision;
    }
    return out->count>0;
}

int feed_parse(Feed *out,const uint8_t *wire,size_t size) {
    return parse(out,wire,size,LAN,NULL);
}

int feed_github(Feed *out,const uint8_t *wire,size_t size) {
    return parse(out,wire,size,GITHUB,NULL);
}

int feed_receipt(Feed *out,const uint8_t *wire,size_t size,const char *name) {
    return parse(out,wire,size,RECEIPT,name);
}

int feed_evidence(Feed *out,const uint8_t *wire,size_t size) {
    return parse(out,wire,size,RECEIPT,NULL);
}

int feed_check(const Listing *entry,const uint8_t *data,size_t length) {
    if (entry->size!=length) return 0;
    Package pkg;
    uint8_t digest[64];
    crypto_sha512(digest,data,length);
    return !memcmp(digest,entry->digest,64) && package_parse(&pkg,data,length,entry->name)
        && (!entry->runtime || package_runtime(&pkg)==entry->runtime)
        && !strcmp(pkg.cover.title,entry->title);
}

static int sextet(uint8_t c) {
    if (c>='A' && c<='Z') return c-'A';
    if (c>='a' && c<='z') return c-'a'+26;
    if (c>='0' && c<='9') return c-'0'+52;
    return c=='+' ? 62 : c=='/' ? 63 : -1;
}

// Decode in place. The catalog length determines the exact padding.
int feed_unpack(const Listing *entry,uint8_t *wire,size_t length) {
    if (length>WIRE_MAX || length!=((entry->size+2)/3)*4+1 || wire[length-1]!='\n') return 0;
    size_t used=0;
    for (size_t i=0;i<length-1;i+=4) {
        unsigned remaining=entry->size-used;
        int a=sextet(wire[i]), b=sextet(wire[i+1]), c=sextet(wire[i+2]), d=sextet(wire[i+3]);
        if (a<0 || b<0 || (remaining>=2 ? c<0 : wire[i+2]!='=' || (b&15))
            || (remaining>=3 ? d<0 : wire[i+3]!='=' || (remaining==2 && (c&3)))) return 0;
        wire[used++]=(uint8_t)((a<<2)|(b>>4));
        if (remaining>=2) wire[used++]=(uint8_t)((b<<4)|(c>>2));
        if (remaining>=3) wire[used++]=(uint8_t)((c<<6)|d);
    }
    return feed_check(entry,wire,used);
}
