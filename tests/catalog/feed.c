#include "feed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t buf[WIRE_MAX+1], orig[WIRE_MAX+1];

static size_t read_file(const char *file,uint8_t *data) {
    FILE *f=fopen(file,"rb");
    assert(f);
    size_t n=fread(data,1,WIRE_MAX+1,f);
    assert(feof(f) && n && n<=WIRE_MAX && !fclose(f));
    return n;
}

int main(void) {
    Feed feed;
    size_t n=read_file("feed/index.txt",buf);
    assert(!feed_parse(&feed,buf,n) && feed_evidence(&feed,buf,n));
    buf[65]^=1;
    assert(!feed_evidence(&feed,buf,n));
    n=read_file("feed/" LAN_INDEX,buf);
    assert(feed_parse(&feed,buf,n) && feed_evidence(&feed,buf,n));
    assert(!feed_github(&feed,buf,n));
    n=read_file("feed/library.txt",buf);
    assert(!feed_github(&feed,buf,n) && feed_evidence(&feed,buf,n));
    n=read_file("feed/" FEED_INDEX,buf);
    assert(!feed_parse(&feed,buf,n) && feed_evidence(&feed,buf,n));
    for (size_t i=0;i<n;i+=11) assert(!feed_github(&feed,buf,i));
    for (size_t i=0;i<n;i+=13) {
        buf[i]^=1;
        assert(!feed_github(&feed,buf,n) && !feed_evidence(&feed,buf,n));
        buf[i]^=1;
    }
    assert(feed_github(&feed,buf,n) && feed.count==3);
    for (int i=0;i<feed.count;i++) {
        Listing *entry=&feed.items[i];
        char file[80];
        snprintf(file,sizeof file,"feed/%s.txt",entry->name);
        n=read_file(file,buf);
        assert(!feed_unpack(entry,buf,n-1));
        assert(feed_unpack(entry,buf,n));
        snprintf(file,sizeof file,"build/%s",entry->name);
        assert(read_file(file,orig)==entry->size && !memcmp(buf,orig,entry->size));
        Listing mismatch=*entry;
        mismatch.runtime=2;
        assert(!feed_check(&mismatch,orig,entry->size));
        orig[137]^=1;
        assert(!feed_check(entry,orig,entry->size));
    }
    puts("Live and LAN catalogs, tamper rejection and package matching passed");
}
