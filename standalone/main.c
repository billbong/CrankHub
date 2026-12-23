#include "pd_api.h"
#include "session.h"
#include "ink.h"
#ifndef DIRECT_BLACKTIDE
#include "controls.h"
#include "package_name.h"
#ifndef FOOTER_Y
#define FOOTER_Y 229
#endif
static int paused,help;
#endif
static PlaydateAPI *pd;
static Session session;
#ifndef DIRECT_BLACKTIDE
static Package game;
#endif
static PDSynth *synth;

// Mirror the hub cue mapping here so the replay can compare both SDK call streams.
static void play(Cue cue) {
    static const float hz[]={0,174,587,784,110,82,1047};
    static const float length[]={0,.018f,.046f,.12f,.18f,.14f,.22f};
    if (synth && cue!=SILENT)
        pd->sound->synth->playNote(synth,hz[cue],cue==FIRE ? .09f : .32f,length[cue],0);
}

static void shutdown_game(void) {
    if (synth) pd->sound->synth->freeSynth(synth);
    synth=NULL;
    if (!session_close(&session)) pd->system->error("Lua imbalance");
}

#ifdef DIRECT_BLACKTIDE
static void prompts(int docked) {
    // The native panel already handles docking, refits and retry.
    if (session.phase==SAIL && docked) box(36,166,328,7,0);
    if (session.phase==WON || session.phase==LOST) {
        box(36,174,328,7,0);
        centered(174,session.phase==WON ? "A   NEXT VOYAGE" : "A   RETRY",1,1);
    }
}
#else
static const uint8_t payload[]={
#include "payload.inc"
};
// Replace the hub prompts using the fixture layout.
static void prompts(int docked) {
    int ended=session.phase!=SAIL;
    box(FOOTER_X,FOOTER_Y,FOOTER_WIDTH,9,0);
    if (!ended && !docked && !paused) text(348,FOOTER_Y,"B PAUSE",1,1);
    if (ended && !help) {
        box(46,159,308,7,0);
        centered(159,"A   RETRY     B   HELP",1,1);
    } else if (help || paused || docked) {
        box(46,64,308,112,0);
        centered(78,help ? "CONTROLS" : docked ? "UNDOCK TO PLAY" : "PAUSED",2,1);
        centered(109,CRANK_HELP,1,1);
        centered(126,ACTION_HELP,1,1);
        if (help) centered(154,"A   RETRY     B   RESULTS",1,1);
        else if (!docked) centered(154,"B   RESUME",1,1);
    }
}

#endif

static int update(void *unused) {
    (void)unused;
    PDButtons held,pushed,released;
    pd->system->getButtonState(&held,&pushed,&released);
    Input in={.ms=pd->system->getCurrentTimeMilliseconds(),
        .docked=pd->system->isCrankDocked(), .angle=pd->system->getCrankAngle(),
        .dx=!!(held & kButtonRight)-!!(held & kButtonLeft),
#ifdef DIRECT_BLACKTIDE
        .horizontal=!!(pushed & kButtonRight)-!!(pushed & kButtonLeft),
#endif
#if defined(LOCAL_LUA_DPAD) || defined(DIRECT_BLACKTIDE)
        .dy=!!(held & kButtonDown)-!!(held & kButtonUp),
#endif
        .a=!!(pushed & kButtonA)};
    int docked=in.docked;
#ifndef DIRECT_BLACKTIDE
    if (pushed & kButtonB) {
        if (session.phase!=SAIL) help=!help;
        else if (!in.docked) paused=!paused;
        in.a=0;
    }
    if (in.a) help=0;
    in.docked=docked || paused;
#endif
    Cue cue;
    if (!session_frame(&session,in,pd->graphics->getFrame(),&cue)) {
        shutdown_game();
        pd->system->error("Direct frame failed");
        return 0;
    }
    prompts(docked);
    play(cue);
    pd->graphics->markUpdatedRows(0,HEIGHT-1);
    return 1;
}
int eventHandler(PlaydateAPI *api,PDSystemEvent event,uint32_t arg) {
    (void)arg;
    if (event==kEventInit) {
        pd=api;
#ifdef DIRECT_BLACKTIDE
        if (!session_start(&session,BLACKTIDE,1000)) {
#else
        paused=help=0;
        if (!package_parse(&game,payload,sizeof payload,PACKAGE_NAME) ||
            !session_package(&session,&game,1000)) {
#endif
            pd->system->error("Direct startup failed");
            return 0;
        }
        synth=pd->sound->synth->newSynth();
        if (synth) pd->sound->synth->setWaveform(synth,kWaveformTriangle);
        pd->display->setRefreshRate(50);
        pd->system->setUpdateCallback(update,NULL);
    } else if (event==kEventResume || event==kEventUnlock) session_resume(&session);
    else if (event==kEventTerminate) shutdown_game();
    return 0;
}
