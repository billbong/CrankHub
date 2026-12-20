#ifndef HUB_CRC32_H
#define HUB_CRC32_H
#include <stdint.h>
#include <stddef.h>

// CRC-32 detects incomplete copies. It does not authenticate a publisher.
static uint32_t crc32_bytes(const uint8_t *data,size_t size) {
    uint32_t crc=UINT32_MAX;
    for (size_t i=0;i<size;i++) {
        crc^=data[i];
        for (int j=0;j<8;j++) crc=(crc>>1)^((crc&1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

#endif
