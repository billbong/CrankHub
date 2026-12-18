#include "feed.h"
#include "monocypher-ed25519.h"
#include <string.h>

static const uint8_t pinned[32]={
#include "feed_key.inc"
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

int feed_parse(Feed *out,const uint8_t *wire,size_t size) {
    memset(out,0,sizeof *out);
    if (size<=204 || size>FEED_MAX || memchr(wire,0,size) || wire[64]!='\n'
        || wire[193]!='\n' || memcmp(wire+194,"CRANKHUB1\n",10)) return 0;
    uint8_t key[32],sig[64],hash[64];
    if (!unhex(key,wire,32) || !unhex(sig,wire+65,64)
        || crypto_ed25519_check(sig,key,wire+194,size-194)) return 0;
    out->official=!memcmp(key,pinned,32);
    crypto_sha512(hash,wire,64);
    for (int i=0;i<24;i++)
        out->fingerprint[i]="0123456789ABCDEF"[(hash[i/2]>>(i%2 ? 0 : 4))&15];
    const uint8_t *p=wire+204,*end=wire+size;
    while (p<end) {
        if (out->count>=SLOT_LIMIT) return 0;
        Listing *entry=&out->items[out->count];
        char bytes[6];
        if (!field(entry->name,sizeof entry->name,&p,end) || !package_name(entry->name)
            || !field(entry->title,sizeof entry->title,&p,end) || !field(bytes,sizeof bytes,&p,end)) return 0;
        for (const char *q=entry->title;*q;q++) if (*q<'A' || *q>'Z') return 0;
        for (const char *q=bytes;*q;q++) {
            if (*q<'0' || *q>'9') return 0;
            entry->size=entry->size*10+(*q-'0');
        }
        if (entry->size<=132 || entry->size>PACKAGE_LIMIT || end-p<129 || p[128]!='\n'
            || !unhex(entry->digest,p,64)) return 0;
        p+=129;
        for (int i=0;i<out->count;i++) if (!strcmp(entry->name,out->items[i].name)) return 0;
        out->count++;
    }
    return out->count>0;
}

int feed_check(const Listing *entry,const uint8_t *data,size_t length) {
    if (entry->size!=length) return 0;
    Package pkg;
    uint8_t digest[64];
    crypto_sha512(digest,data,length);
    return !memcmp(digest,entry->digest,64) && package_parse(&pkg,data,length,entry->name)
        && !strcmp(pkg.cover.title,entry->title);
}

static int sextet(uint8_t c) {
    if (c>='A' && c<='Z') return c-'A';
    if (c>='a' && c<='z') return c-'a'+26;
    if (c>='0' && c<='9') return c-'0'+52;
    return c=='+' ? 62 : c=='/' ? 63 : -1;
}

// Decode in place. The signed length determines the exact padding.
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
