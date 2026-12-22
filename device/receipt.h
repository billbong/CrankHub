#ifndef HUB_RECEIPT_H
#define HUB_RECEIPT_H
#include "pd_api.h"
#include "feed.h"

typedef struct {
    uint8_t publisher[64];
    Listing item;
} Receipt;

// Byte count on success, -1 on error including a file larger than cap.
int pd_read_data(const struct playdate_file *disk,const char *path,uint8_t *bytes,size_t cap);
// Resolve one exact filename. Callers still verify the returned identity
// against the active download, package or earlier save.
int pd_receipt(const struct playdate_file *disk,const char *name,Receipt *out);
#endif
