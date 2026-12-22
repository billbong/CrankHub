// Instrument a private copy of the player at its session boundary.
#include "session.h"
#include "pd_api.h"

static int sample_frame(Session *,Input,uint8_t *,Cue *);
static int sample_close(Session *);
#define session_frame sample_frame
#define session_close sample_close
#include "player.c"
#undef session_frame
#undef session_close

static int started,scored;
static struct {
    unsigned count,ms,window,frames,low,max;
} gaps;

static void measure(unsigned gap) {
    gaps.count++;
    gaps.ms+=gap;
    if (gap>gaps.max) gaps.max=gap;
    gaps.frames++;
    gaps.window+=gap;
    if (gaps.window>=1000) {
        unsigned fps=(1000*gaps.frames+gaps.window/2)/gaps.window;
        if (!gaps.low || fps<gaps.low) gaps.low=fps;
        gaps.window=gaps.frames=0;
    }
}

static void sample(Session *s,const char *phase) {
    pd->system->logToConsole("cart-lua %s %s live_bytes=%u peak_bytes=%u",phase,
        s->package->cover.id,(unsigned)s->game.lua.live,(unsigned)s->game.lua.peak);
}

static int sample_frame(Session *s,Input in,uint8_t *pixels,Cue *sound) {
    if (s->package && !started) {
        sample(s,"entry");
        started=1;
    }
    if (!in.docked && s->phase==SAIL && s->clock.running)
        measure(in.ms-s->clock.last);
    int ok=session_frame(s,in,pixels,sound);
    if (ok && s->package && !scored && s->score>0) {
        sample(s,"active");
        scored=1;
    }
    return ok;
}

static int sample_close(Session *s) {
    if (gaps.ms) pd->system->logToConsole("active avg_fps=%u low_fps=%u max_ms=%u",
        (1000*gaps.count+gaps.ms/2)/gaps.ms,gaps.low,gaps.max);
    memset(&gaps,0,sizeof gaps);
    if (started) sample(s,"exit");
    int ok=session_close(s);
    if (ok && started) pd->system->logToConsole("cart-lua closed live_bytes=0");
    started=scored=0;
    return ok;
}
