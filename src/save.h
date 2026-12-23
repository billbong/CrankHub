#ifndef HUB_SAVE_H
#define HUB_SAVE_H
#include <stdint.h>
#include "game_memory.h"
#include <stddef.h>

// Internal only. Caller supplies a verified package and approved publisher.
typedef struct {
    uint8_t publisher[64]; // canonical lowercase hex
    char id[16];
    unsigned revision;
    uint8_t digest[64];
} SaveBuild;

typedef enum { SAVE_ERROR=-1, SAVE_MISSING=0, SAVE_OK=1, SAVE_RECOVERED=2, SAVE_RESTORED=3, SAVE_MIGRATED=4 } SaveResult;

// Single writer. Read requires an exact size. Missing means confirmed absent.
// Write must flush and close. Replace must atomically rename or leave old intact.
typedef struct {
    SaveResult (*read)(const char *,uint8_t *,size_t);
    int (*write)(const char *,const uint8_t *,size_t);
    int (*replace)(const char *,const char *);
    // Confirm an older record against independent installation evidence.
    int (*prior)(const SaveBuild *,unsigned,const uint8_t *);
    // Retire only inactive generations or verified, superseded rollback files.
    int (*retire)(const char *);
} SaveFiles;

// Read-only metadata. Never migrate a record just to display its revision.
typedef struct { unsigned revision,best,milestone,version; } SaveInfo;
SaveResult save_inspect(const SaveFiles *,const SaveBuild *,SaveInfo *);

typedef struct {
    GameMemory memory;
    unsigned best,milestone,generation;
} SaveState;
SaveResult state_open(const SaveFiles *,const SaveBuild *,unsigned version,SaveState *);
SaveResult state_upgrade(const SaveFiles *,const SaveBuild *,unsigned version,const Migration *,SaveState *);
int state_store(const SaveFiles *,const SaveBuild *,SaveState *);

// Only the verified launcher may activate, migrate or recover a save.
// Ordinary reads and checkpoints never initiate recovery.
SaveResult save_activate(const SaveFiles *,const SaveBuild *,unsigned *best,unsigned *milestone);

// Monotonic unlock, 0 = no milestone. Zero keeps the 0.9.0 wire format.
SaveResult save_progress(const SaveFiles *,const SaveBuild *,unsigned *best,unsigned *milestone);
int save_checkpoint(const SaveFiles *,const SaveBuild *,unsigned best,unsigned milestone,int create);
SaveResult save_load(const SaveFiles *,const SaveBuild *,unsigned *best);
// Creation is explicit. Updating a best score requires the active build.
int save_score(const SaveFiles *,const SaveBuild *,unsigned best,int create);
// Move an existing score to a strictly newer verified revision.
int save_advance(const SaveFiles *,const SaveBuild *);
#endif
