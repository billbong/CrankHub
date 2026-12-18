#include "pd_api.h"
#include "session.h"
static PlaydateAPI *pd;
static Session session;
static Package game;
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
        session_close(&session);
        pd->system->error("Skywire frame failed");
        return 0;
    }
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
        pd->display->setRefreshRate(50);
        pd->system->setUpdateCallback(update,NULL);
    } else if (event==kEventResume || event==kEventUnlock) session_resume(&session);
    else if (event==kEventTerminate && !session_close(&session)) pd->system->error("Lua imbalance");
    return 0;
}
