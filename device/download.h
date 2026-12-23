#ifndef HUB_DOWNLOAD_H
#define HUB_DOWNLOAD_H
#include "pd_api.h"
#include "arcade.h"
#include "feed.h"

void downloads_usage(const struct playdate_file *file,Arcade *arcade);
void downloads_open(PlaydateAPI *api,Arcade *arcade,uint8_t buffer[WIRE_MAX+1]);
void downloads_close(void);
// A closed list, address page or dismissed error can return to the local picker.
enum { CHOOSE_SOURCE=-2 };
// After a 1 result, refresh the library before acknowledging this installation.
void downloads_installed(uint8_t *pixels);
// Otherwise -1 on cancel, 0 while browsing, 1 on installation.
int downloads_frame(Input in,uint8_t *pixels);
const char *downloads_name(void);
int downloads_verified(const uint8_t *bytes,size_t size);
#endif
