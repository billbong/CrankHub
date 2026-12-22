#ifndef HUB_PACKAGE_H
#define HUB_PACKAGE_H
#include <stdint.h>
#include <stddef.h>

enum {
    HUB_RUNTIME=2, SLOT_LIMIT=20, SOURCE_LIMIT=16384, STAMP_BYTES=64, HEADER_BYTES=64,
    PACKAGE_LIMIT=HEADER_BYTES+STAMP_BYTES+SOURCE_LIMIT+4, NAME_BYTES=32
};

typedef struct {
    char id[16], title[10], hint[18];
    unsigned revision;
    uint32_t checksum;
    uint8_t stamp[STAMP_BYTES];
} Cover;

// Source points into the caller's validated buffer. Keep it alive across retries.
typedef struct {
    Cover cover;
    const char *source;
    size_t length;
} Package;

unsigned package_runtime(const Package *p);
int package_name(const char *file);
int package_parse(Package *p,const uint8_t *bytes,size_t size,const char *file);
#endif
