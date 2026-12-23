#include "pd_api.h"
#include "download.h"
#include "arcade.h"
#include "session.h"
#include "save_pd.h"
#include "ink.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static PlaydateAPI *pd;

#if TARGET_PLAYDATE
void abort(void) {
    pd->system->error("Unprotected Lua failure");
    for (;;) {}
}
#endif

static enum { HUB, GAME, SHOP } view;
static Arcade arcade;
static Session session;
static PDSynth *synth;
static int crank_sounds;
static PDButtons blocked;

// Browse only data-folder files. The single buffer is reused until a game starts,
// then stays immutable for the entire session, including retries.
static uint8_t bytes[WIRE_MAX+1];
static Package loaded;
// Separate the number of playable IDs from legacy USB copies. Keep a
// bounded snapshot for confirmation and one spare entry during an update.
enum { FILE_LIMIT=64, PREFIX=sizeof "Cartridges/"-1 };
typedef struct {
    char path[PREFIX+NAME_BYTES];
    uint32_t checksum;
    int slot;
} Cartridge;
static Cartridge files[FILE_LIMIT];
static int newest[SLOT_LIMIT],candidates,overflow;

static void collect(const char *name,void *ud) {
    (void)ud;
    size_t n=strlen(name);
    if (n<6 || strcmp(name+n-6,".crank")) return;
    if (!package_name(name)) { arcade.skipped=1; return; }
    if (candidates>=FILE_LIMIT) { overflow=arcade.skipped=1; return; }
    int at=candidates++;
    while (at && strcmp(name,files[at-1].path+PREFIX)<0) {
        files[at]=files[at-1];
        at--;
    }
    files[at]=(Cartridge){.path="Cartridges/",.slot=-1};
    strcat(files[at].path,name);
}

static const char *cart_path(int slot) {
    return files[newest[slot]].path;
}

static int read_package(const char *path) {
    SDFile *f=pd->file->open(path,kFileReadData);
    if (!f) return 0;
    unsigned n=0;
    int count=0;
    while (n<PACKAGE_LIMIT+1) {
        count=pd->file->read(f,bytes+n,PACKAGE_LIMIT+1-n);
        if (count<=0) break;
        n+=(unsigned)count;
    }
    int closed=pd->file->close(f)==0;
    return closed && count==0 && package_parse(&loaded,bytes,n,path+sizeof "Cartridges/"-1);
}

static void discover(void) {
    arcade.count=arcade.skipped=candidates=overflow=0;
    pd->file->mkdir("Cartridges");
    if (pd->file->listfiles("Cartridges",collect,NULL,0)!=0 || overflow) {
        arcade.skipped=1;
        return;
    }
    // Canonical filenames keep equal IDs adjacent, but 10 sorts before 2.
    for (int i=0;i<candidates;i++) {
        Cartridge *f=&files[i];
        if (!read_package(f->path)) { arcade.skipped=1; continue; }
        int slot=arcade.count-1;
        if (slot<0 || strcmp(arcade.covers[slot].id,loaded.cover.id)) {
            if (arcade.count==SLOT_LIMIT) { arcade.skipped=1; continue; }
            slot=arcade.count++;
            arcade.copies[slot]=arcade.total[slot]=0;
        }
        f->slot=slot;
        f->checksum=loaded.cover.checksum;
        unsigned size=HEADER_BYTES+STAMP_BYTES+loaded.length+4;
        arcade.total[slot]+=size;
        arcade.copies[slot]++;
        if (arcade.copies[slot]==1 || loaded.cover.revision>arcade.covers[slot].revision) {
            arcade.covers[slot]=loaded.cover;
            arcade.size[slot]=size;
            newest[slot]=i;
        }
    }
    if (candidates==FILE_LIMIT) arcade.skipped=1; // No room for an incoming revision.
}

// Validate the entire original selection before removing anything. Keep
// the playable version until last so a failed cleanup cannot reveal an old one.
static int remove_copies(int slot) {
    if (slot<0 || slot>=arcade.count || overflow || !pd->file->unlink) return 0;
    for (int i=0;i<candidates;i++) if (files[i].slot==slot) {
        if (!read_package(files[i].path) || loaded.cover.checksum!=files[i].checksum ||
            strcmp(loaded.cover.id,arcade.covers[slot].id)) return 0;
    }
    for (int i=0;i<candidates;i++) if (files[i].slot==slot && i!=newest[slot])
        if (pd->file->unlink(files[i].path,0)!=0) return -1;
    return pd->file->unlink(cart_path(slot),0)==0 ? 1 : -1;
}

// Read the selected file and its receipt only on entry. No Lua, writes or network.
static void inspect_cartridge(void) {
    int slot=arcade.cursor;
    arcade.record[0]=0;
    if (!read_package(cart_path(slot)) || loaded.cover.checksum!=files[newest[slot]].checksum) {
        strcpy(arcade.save,"GAME FILE CHANGED");
        return;
    }
    SaveInfo info;
    int verified;
    SaveResult status=pd_save_inspect(pd->file,cart_path(slot)+PREFIX,bytes,
        HEADER_BYTES+STAMP_BYTES+loaded.length+4,&info,&verified);
    if (!verified) strcpy(arcade.save,"SAVE NOT VERIFIED");
    else if (status==SAVE_MISSING) strcpy(arcade.save,"NO SAVE YET");
    else if (status!=SAVE_OK) strcpy(arcade.save,"SAVE UNAVAILABLE  S01");
    else {
        if (info.version) snprintf(arcade.save,sizeof arcade.save,"SAVE R%04u  FORMAT %u",
                                  info.revision,info.version);
        else snprintf(arcade.save,sizeof arcade.save,"SAVE R%04u",info.revision);
        snprintf(arcade.record,sizeof arcade.record,"BEST %06u    MILESTONE %u",info.best,info.milestone);
    }
}

static void remove_cartridge(void) {
    int slot=arcade.cursor;
    home(&arcade,0);
    int removed=remove_copies(slot);
    if (removed) discover();
    if (arcade.cursor>=arcade.count) arcade.cursor=arcade.count ? arcade.count-1 : 0;
    if (arcade.selected>=GAME_COUNT) {
        if (removed==1 && arcade.selected>GAME_COUNT+slot) arcade.selected--;
        if (arcade.selected>=GAME_COUNT+arcade.count)
            arcade.selected=arcade.count ? GAME_COUNT+arcade.count-1 : BLACKTIDE;
    }
    arcade.page=removed==1 ? GAMES : REMOVE_ERROR;
}

// Retire the pre-download snapshot only after publication and final readback.
// A failed cleanup leaves the new version playable and all remaining bytes counted.
static int installed(void) {
    const char *name=downloads_name();
    char path[PREFIX+NAME_BYTES]="Cartridges/";
    strcat(path,name);
    int slot=-1;
    for (int i=0;i<arcade.count;i++) {
        size_t n=strlen(arcade.covers[i].id);
        if (!strncmp(name,arcade.covers[i].id,n) && name[n]=='-') slot=i;
    }
    if (slot>=0 && read_package(path) && loaded.cover.revision>arcade.covers[slot].revision &&
        downloads_verified(bytes,HEADER_BYTES+STAMP_BYTES+loaded.length+4))
        remove_copies(slot);
    arcade.selected=BLACKTIDE;
    discover();
    for (int i=0;i<arcade.count;i++)
        if (!strcmp(cart_path(i)+PREFIX,name)) arcade.selected=GAME_COUNT+i;
    return arcade.selected!=BLACKTIDE;
}

static struct {
    const SaveFiles *files;
    SaveBuild build;
    SaveState state;
    unsigned best,peak,milestone;
    int create,pending,warning,recovered,restored,retry,docked;
} progress;

// Bind only after Lua has initialized and rendered a successful first frame.
static void bind_progress(void) {
    progress.pending=0;
    int index=arcade.selected-GAME_COUNT;
    if (index<0) {
        // Stable score identities for built-ins. Never interpret Tide as Lua data.
        if (!pd->file || !pd->file->stat) return;
        memset(progress.build.publisher,'0',sizeof progress.build.publisher);
        strcpy(progress.build.id,session.id==BLACKTIDE ? "blacktide" : "moonshift");
        progress.build.revision=1;
        const SaveFiles *disk=pd_save_files(pd->file);
        SaveResult status=disk ? save_activate(disk,&progress.build,&progress.best,
                                               &progress.milestone) : SAVE_ERROR;
        if (status==SAVE_ERROR) { progress.warning=150; return; }
        progress.files=disk;
        progress.peak=progress.best;
        progress.create=status==SAVE_MISSING;
        progress.recovered=status==SAVE_RECOVERED ? 150 : 0;
        return;
    }
    int unavailable;
    const SaveFiles *fs=pd_save_official(pd->file,&progress.build,
        cart_path(index)+PREFIX,bytes,HEADER_BYTES+STAMP_BYTES+loaded.length+4,&unavailable);
    if (!fs) {
        if (unavailable) progress.warning=150;
        return;
    }
    SaveResult result;
    LuaRuntime *rt=&session.game.lua;
    if (rt->memory.version) {
        result=state_upgrade(fs,&progress.build,rt->memory.version,&rt->migration,&progress.state);
        progress.best=progress.state.best;
        progress.milestone=progress.state.milestone;
        if (result!=SAVE_ERROR) rt->memory=progress.state.memory;
    } else result=save_activate(fs,&progress.build,&progress.best,&progress.milestone);
    if (result==SAVE_ERROR) {
        progress.warning=150;
        return;
    }
    if (result==SAVE_RECOVERED || result==SAVE_RESTORED) progress.recovered=150;
    progress.restored=result==SAVE_RESTORED;
    session.game.lua.milestone=progress.milestone;
    progress.peak=progress.best;
    progress.files=fs;
    progress.create=result==SAVE_MISSING;
}

static void checkpoint(void) {
    if (!progress.files) return;
    unsigned milestone=session.package ? session.game.lua.milestone : 0;
    const GameMemory *memory=session.package ? &session.game.lua.memory : NULL;
    if (progress.peak<=progress.best && milestone<=progress.milestone &&
        (!memory || !memcmp(memory->words,progress.state.memory.words,sizeof memory->words))) return;
    int ok;
    if (memory && memory->version) {
        SaveState next={*memory,progress.peak,milestone,progress.state.generation};
        ok=state_store(progress.files,&progress.build,&next);
        if (ok) progress.state=next;
    } else ok=save_checkpoint(progress.files,&progress.build,progress.peak,milestone,progress.create);
    if (ok) {
        progress.milestone=milestone;
        progress.best=progress.peak;
        progress.create=0;
        progress.warning=progress.retry=0;
    } else {
        progress.warning=150;
        progress.retry=1;
        pd->system->logToConsole("Could not save progress");
    }
}

static int launch(unsigned seed) {
    memset(&progress,0,sizeof progress);
    int index=arcade.selected-GAME_COUNT;
    if (index<0) {
        progress.pending=session_start(&session,(GameId)arcade.selected,seed);
        return progress.pending;
    }
    if (index>=arcade.count || !read_package(cart_path(index))
        || loaded.cover.checksum!=arcade.covers[index].checksum) return 0;
    progress.pending=session_package(&session,&loaded,seed);
    return progress.pending;
}

static void stop_audio(void) {
    if (synth) {
        pd->sound->synth->stop(synth);
        pd->sound->synth->freeSynth(synth);
    }
    synth=NULL;
}

static void play(Cue sound) {
    static const float hz[] = {0, 174, 587, 784, 110, 82, 1047};
    static const float length[] = {0, .018f, .046f, .12f, .18f, .14f, .22f};
    if (sound && synth && !arcade.mute)
        pd->sound->synth->playNote(synth,hz[sound],sound==FIRE ? .09f : .32f,length[sound],0);
}

static void start_audio(void) {
    if (synth || arcade.mute) return;
    synth=pd->sound->synth->newSynth();
    if (synth) pd->sound->synth->setWaveform(synth,kWaveformTriangle);
}


static void leave(int error) {
    if (view==SHOP) downloads_close();
    if (view==GAME) {
        if (!error) {
            // A result checkpoint already gets its retry here. A first write
            // on clean exit gets one more attempt before teardown.
            int retry=progress.retry;
            checkpoint();
            if (!retry && progress.retry) checkpoint();
        }
        if (!session_close(&session)) pd->system->error("Lua allocation imbalance");
        pd->system->setCrankSoundsDisabled(crank_sounds);
    }
    stop_audio();
    view=HUB;
    home(&arcade,error);
    pd->display->setRefreshRate(50);
}

static int direction(PDButtons state,PDButtons negative,PDButtons positive) {
    return !!(state & positive)-!!(state & negative);
}

static int update(void *ud) {
    (void)ud;
    PDButtons held, pushed, released;
    pd->system->getButtonState(&held,&pushed,&released);
    blocked &= held;
    PDButtons usable=held & ~blocked;
    Input in={
        .ms=pd->system->getCurrentTimeMilliseconds(),
        .docked=pd->system->isCrankDocked(), .angle=pd->system->getCrankAngle(),
        .dx=direction(usable,kButtonLeft,kButtonRight),
        .dy=direction(usable,kButtonUp,kButtonDown),
        .horizontal=direction(pushed,kButtonLeft,kButtonRight),
        .vertical=direction(pushed,kButtonUp,kButtonDown),
        .a=!!(pushed & kButtonA), .b=!!(pushed & kButtonB)
    };
    if (view==HUB) {
        Page previous_page=arcade.page;
        Action action=browse(&arcade,in);
        if (arcade.page==OPTIONS && previous_page!=OPTIONS) downloads_usage(pd->file,&arcade);
        if (action==INSPECT) inspect_cartridge();
        if (action==REMOVE_CART) remove_cartridge();
        if (action==DOWNLOAD) {
            downloads_open(pd,&arcade,bytes);
            in=(Input){.ms=in.ms};
            view=SHOP;
        }
        if (action==PLAY) {
            stop_audio();
            blocked=held;
            in.a=in.b=in.dx=in.dy=0;
            view=GAME;
            crank_sounds=pd->system->setCrankSoundsDisabled(1);
            if (!launch(in.ms)) leave(1);
            else start_audio();
        } else if (arcade.mute) stop_audio();
        else if (arcade.click) {
            start_audio();
            play(FIRE);
        }
    } else if (view==GAME && in.b) leave(0);
    uint8_t *pixels=pd->graphics->getFrame();
    if (view==SHOP) {
        int result=downloads_frame(in,pixels);
        if (result==CHOOSE_SOURCE) {
            view=HUB;
            arcade.page=SOURCES;
        } else if (result>0) {
            if (installed()) downloads_installed(pixels);
            else leave(1);
        } else if (result<0) leave(0);
    }
    if (view==GAME) {
        Cue sound;
        Scene previous=session.phase;
        if (!session_frame(&session,in,pixels,&sound)) leave(1);
        else {
            play(sound);
            if (progress.pending) bind_progress();
            if (progress.files) {
                if ((unsigned)session.score>progress.peak) progress.peak=session.score;
                if ((previous==SAIL && session.phase!=SAIL) ||
                    ((!session.package || session.game.lua.memory.version) && in.docked && !progress.docked)) checkpoint();
                progress.docked=in.docked;
                if (session.phase==SAIL && in.docked) {
                    int y=session.id==BLACKTIDE ? 121 : 133;
                    text(166,y,"BEST",1,1);
                    number(198,y,progress.best,6,1,1);
                }
            }
        }
    }
    if (view==HUB) arcade_draw(&arcade,pixels);
    if (progress.warning && (view==GAME || (view==HUB && arcade.page==LIBRARY))) {
        progress.warning--;
        box(98,181,240,22,0);
        text(105,185,"SAVE UNAVAILABLE",2,1);
        text(308,188,"S01",1,1);
    } else if (progress.recovered && view==GAME) {
        progress.recovered--;
        box(44,181,312,22,0);
        centered(185,progress.restored ? "PREVIOUS SAVE RESTORED" : "BACKUP KEPT   NEW SAVE",2,1);
    }
    pd->graphics->markUpdatedRows(0,HEIGHT-1);
    return 1;
}

int eventHandler(PlaydateAPI *api, PDSystemEvent event, uint32_t arg) {
    (void)arg;
    if (event==kEventInit) {
        pd=api;
        view=HUB;
        blocked=0;
        arcade=(Arcade){.still=pd->system->getReduceFlashing()};
        discover();
        pd->display->setRefreshRate(50);
        pd->system->setUpdateCallback(update,NULL);
    } else if (event==kEventResume || event==kEventUnlock) {
        if (view==HUB && arcade.page==CONFIRM_REMOVE) arcade.option=0;
        if (view==GAME && progress.retry) checkpoint();
        session_resume(&session);
        arcade.tracking=0;
        arcade.turn=0;
    } else if (event==kEventTerminate) leave(0);
    return 0;
}
