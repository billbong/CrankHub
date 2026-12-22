// Linux regression budget for one SDK update, including mock callbacks.
// This is a stress limit, not a measurement of the Playdate OS stack.
#include <sys/mman.h>
#include <ucontext.h>

static int limited;
static ucontext_t caller,frame;
static void run_frame(void) {
    assert(callback(NULL)==1);
}

static void limited_frame(void) {
    enum { LIMIT=16*1024, GUARD=64*1024 };
    static unsigned char *region;
    if (!region) {
        region=mmap(NULL,LIMIT+2*GUARD,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
        assert(region!=MAP_FAILED);
        assert(!mprotect(region+GUARD,LIMIT,PROT_READ|PROT_WRITE));
    }
    assert(!getcontext(&frame));
    frame.uc_stack.ss_sp=region+GUARD;
    frame.uc_stack.ss_size=LIMIT;
    frame.uc_stack.ss_flags=0;
    frame.uc_link=&caller;
    makecontext(&frame,run_frame,0);
    assert(!swapcontext(&caller,&frame));
}
