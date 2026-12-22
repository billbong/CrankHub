#include "package.h"
#include "crc32.h"
#include <string.h>

static uint32_t u32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static int lower(char c) { return c>='a' && c<='z'; }
static int digit(char c) { return c>='0' && c<='9'; }

int package_name(const char *file) {
    if (!file || !lower(*file)) return 0;
    int i=1;
    while (i<16 && (lower(file[i]) || digit(file[i]))) i++;
    if (i==16 || file[i++]!='-' || !digit(file[i]) || file[i]=='0') return 0;
    int start=i;
    while (i-start<4 && digit(file[i])) i++;
    return !strcmp(file+i,".crank");
}

static int field(const char *s,size_t width,int title) {
    size_t i=0;
    for (;i<width && s[i];i++) {
        if (s[i]>='A' && s[i]<='Z') continue;
        if (title || (s[i]!=' ' && !digit(s[i]))) return 0;
    }
    if (!i || i==width || s[0]==' ' || s[i-1]==' ') return 0;
    for (;i<width;i++) if (s[i]) return 0;
    return 1;
}

// Keep the format readable by 0.20, which already supports sprite games.
unsigned package_runtime(const Package *p) {
    static const char marker[]="-- CrankHub runtime ";
    const size_t n=sizeof marker-1;
    if (p->length<n || memcmp(p->source,marker,n)) return 1;
    if (p->length<=n+2 || p->source[n]<'2' || p->source[n]>'9' || p->source[n+1]!='\n') return 0;
    return (unsigned)(p->source[n]-'0');
}

int package_parse(Package *p,const uint8_t *b,size_t n,const char *file) {
    if (!p || !b || !package_name(file) || n<=HEADER_BYTES+STAMP_BYTES+4 || n>PACKAGE_LIMIT) return 0;
    if (memcmp(b,"CRK\1",4) || b[4]!=1 || b[5]!=0) return 0;
    size_t length=b[6]+256u*b[7];
    if (length+HEADER_BYTES+STAMP_BYTES+4!=n) return 0;
    for (int i=56;i<64;i++) if (b[i]) return 0;
    const char *dash=strchr(file,'-');
    size_t id_len=(size_t)(dash-file);
    if (memcmp(b+12,file,id_len)) return 0;
    for (size_t i=id_len;i<16;i++) if (b[12+i]) return 0;
    unsigned revision=0;
    for (const char *v=dash+1;digit(*v);v++) revision=revision*10+(*v-'0');
    if (revision!=u32(b+8)) return 0;
    Cover c={.revision=revision,.checksum=u32(b+n-4)};
    memcpy(c.id,b+12,sizeof c.id);
    memcpy(c.title,b+28,sizeof c.title);
    memcpy(c.hint,b+38,sizeof c.hint);
    if (!field(c.title,sizeof c.title,1) || !field(c.hint,sizeof c.hint,0)) return 0;
    const char *src=(const char *)b+HEADER_BYTES+STAMP_BYTES;
    if ((uint8_t)*src==0x1b || memchr(src,0,length) || crc32_bytes(b,n-4)!=c.checksum) return 0;
    memcpy(c.stamp,b+HEADER_BYTES,STAMP_BYTES);
    Package result={c,src,length};
    unsigned level=package_runtime(&result);
    if (!level || level>HUB_RUNTIME) return 0;
    *p=result;
    return 1;
}
