#include "pd_api.h"
#include "session.h"
static PlaydateAPI *pd;
static Session session;
static Package game;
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

static const uint8_t payload[]={
#include "payload.inc"
};
static int update(void *unused) {
    (void)unused;
    PDButtons held,pushed,released;
    pd->system->getButtonState(&held,&pushed,&released);
    Input in={.ms=pd->system->getCurrentTimeMilliseconds(),
        .docked=pd->system->isCrankDocked(), .angle=pd->system->getCrankAngle(),
        .a=!!(pushed & kButtonA)};
    Cue cue;
    if (!session_frame(&session,in,pd->graphics->getFrame(),&cue)) {
        shutdown_game();
        pd->system->error("Skywire frame failed");
        return 0;
    }
    play(cue);
    pd->graphics->markUpdatedRows(0,HEIGHT-1);
    return 1;
}
int eventHandler(PlaydateAPI *api,PDSystemEvent event,uint32_t arg) {
    (void)arg;
    if (event==kEventInit) {
        pd=api;
        if (!package_parse(&game,payload,sizeof payload,"skywire-1.crank") ||
            !session_package(&session,&game,1000)) {
            pd->system->error("Skywire startup failed");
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
