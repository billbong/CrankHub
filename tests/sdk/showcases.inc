static void direct_controls(void) {
    uint8_t before[PIXELS_BYTES];
    memcpy(before,pixels,sizeof before);
    int prior=notes;
    tap(kButtonB);
    expect_prompt(-1,78,"PAUSED",2);
    expect_prompt(-1,154,"B   RESUME",1);
    uint8_t frozen[PIXELS_BYTES];
    memcpy(frozen,pixels,sizeof frozen);
    now+=5000;
    tap(kButtonA);
    assert(!memcmp(frozen,pixels,sizeof frozen));
    tap(kButtonB);
    assert(!memcmp(before,pixels,sizeof before) && notes==prior);
    docked=1;
    tap(0);
    expect_prompt(-1,78,"UNDOCK TO PLAY",2);
    docked=0;
    tap(0);
    assert(!memcmp(before,pixels,sizeof before));
    degrees=0; // Fly above the gates without shields until all hull points are gone.
    for (int i=0;i<600;i++) tap(0);
    expect_prompt(-1,78,"SIGNAL LOST",3);
    expect_prompt(-1,159,"A   RETRY     B   HELP",1);
    memcpy(before,pixels,sizeof before);
    tap(kButtonB);
    expect_prompt(-1,78,"CONTROLS",2);
    tap(kButtonB);
    assert(!memcmp(before,pixels,sizeof before));
    tap(kButtonA);
    expect_prompt(348,229,"B PAUSE",1);
    prior=notes;
    tap(kButtonA);
    assert(notes==prior+1 && last_note.hz==110);
    puts("Direct pause, undock, loss, help and retry passed");
}

// Compare the checked cartridge in the hub with the opt-in direct-launch fixture.
static int skywire_replay(PlaydateAPI api,const char *hub,const char *module) {
    enum { STEPS=600, RESULTS=STEPS+600, RETRY=RESULTS+1, FIRST=RETRY+102,
           VICTORY=RETRY+1916, LAST=VICTORY+1 };
    // Fixed crossing ticks and crank targets for seed 25020. Gate one uses
    // the existing shield input. Aim at each subsequent center without feedback.
    static const struct { int tick, angle; } route[]={
        {102,90}, {239,44}, {376,122}, {513,135}, {650,67}, {787,112},
        {898,93}, {1001,139}, {1104,81}, {1207,42}, {1310,62}, {1413,87},
        {1501,105}, {1584,86}, {1667,69}, {1750,85}, {1833,105}, {1916,129}
    };
    uint8_t (*frames)[PIXELS_BYTES]=calloc(STEPS+1,sizeof *frames);
    assert(frames);
    Note expected[STEPS+1]={0};
    static const char *fields[]={"tick","y","hull","score","gates","streak","x","gap",
                                 "half","speed","trail","boost","recharge","flash"};
    enum { FIELDS=sizeof fields/sizeof fields[0] };
    enum { TICK, Y_POS, HULL, SCORE, GATES, STREAK, X_POS, GAP, HALF, SPEED, TRAIL,
           BOOST, RECHARGE, FLASH, FIELD_COUNT };
    _Static_assert((int)FIELD_COUNT==(int)FIELDS,"Skywire field count");
    long long states[LAST+1][FIELDS];
    int matched_notes=0;
    for (int direct=0;direct<2;direct++) {
        if (direct) api.file=NULL;
        void *lib=dlopen(direct?module:(hub?hub:"device/CrankHub.pdx/pdex.so"),RTLD_NOW|RTLD_LOCAL);
        if (!lib) {
            fprintf(stderr,"%s\n",dlerror());
            free(frames);
            return 1;
        }
        int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
        assert(event);
        int (*read_value)(const char *,long long *)=hub ? dlsym(lib,"game_value") : NULL;
        assert(!hub || read_value);
        callback=NULL;
        mounted=!direct;
        degrees=90;
        memset(pixels,0,sizeof pixels);
        event(&api,kEventInit,0);
        assert(callback);
        if (!direct) tap(kButtonLeft);
        notes=0; // Exclude the library navigation sound.
        int recorded=0;
        now=980; // milliseconds() adds 20 before the launch callback seeds Skywire.
        tap(direct?0:kButtonA);
        if (!direct) assert(opened==3 && !handles && live);
        int changes=0;
        int launch_opens=opened, target=0;
        for (int i=0;i<=(hub ? LAST : STEPS);i++) {
            if (i>STEPS) {
                // Miss every remaining gate, then steer and shield on the new run.
                if (i<=RETRY) degrees=0;
                else if (i<=FIRST) degrees=90;
                else if (i<=VICTORY) {
                    if (i-RETRY>route[target].tick) target++;
                    assert(target<18);
                    if (degrees<route[target].angle) degrees++;
                    else if (degrees>route[target].angle) degrees--;
                }
                int prior=notes;
                tap(i==RETRY || i==RETRY+90 ? kButtonA : 0);
                if (i==VICTORY-1) expect_prompt(348,229,direct?"B PAUSE":"B HUB",1);
                if (i==VICTORY) assert(notes==prior+1 && last_note.hz==1047);
                if (i>=VICTORY) {
                    expect_prompt(-1,78,"ALL CLEAR",3);
                    expect_prompt(201,111,"002710",2);
                }
                if (i==RESULTS || i>=VICTORY) {
                    if (i==RESULTS) expect_prompt(-1,78,"SIGNAL LOST",3);
                    expect_prompt(-1,159,direct?"A   RETRY     B   HELP":"A   RETRY     B   HUB",1);
                }
                if (i==RETRY) {
                    assert(now==25020 && opened==launch_opens && !handles);
                    expect_prompt(348,229,direct?"B PAUSE":"B HUB",1);
                }
            } else if (i) {
                degrees=(i*3)%360;
                tap(i%130==9?kButtonA:0);
            }
            if (read_value) for (int j=0;j<FIELDS;j++) {
                long long value;
                if (!read_value(fields[j],&value)) {
                    fprintf(stderr,"Missing or non-integral %s at frame %d\n",fields[j],i);
                    free(frames);
                    return 1;
                }
                if (!direct) states[i][j]=value;
                else if (states[i][j]!=value) {
                    fprintf(stderr,"%s at frame %d: hub %lld, direct %lld\n",
                            fields[j],i,states[i][j],value);
                    free(frames);
                    return 1;
                }
            }
            // Host-specific result screens use different labels. Keep the original
            // image and note trace separate from the extended Lua comparison.
            if (i>STEPS) continue;
            // session_frame emits at most one cue per callback.
            assert(notes==recorded || notes==recorded+1);
            Note actual=notes==recorded ? (Note){0} : last_note;
            recorded=notes;
            if (!direct) expected[i]=actual;
            else if (actual.hz!=expected[i].hz || actual.volume!=expected[i].volume ||
                     actual.length!=expected[i].length) {
                fprintf(stderr,"Audio mismatch at frame %d (expected %.0f Hz, got %.0f Hz)\n",
                        i,expected[i].hz,actual.hz);
                free(frames);
                return 1;
            }
            // Verify each host label, then compare the entire expected image.
            if (!direct) {
                // Later mountain tips can touch the first row of the hub label.
                if (!i) expect_prompt(348,229,"B HUB",1);
                canvas(frames[i],0);
                memcpy(frames[i],pixels,sizeof pixels);
                box(344,229,48,7,0);
                text(348,229,"B PAUSE",1,1);
            } else if (memcmp(frames[i],pixels,sizeof pixels)) {
                fprintf(stderr,"Mismatch frame %d\n",i);
                free(frames);
                return 1;
            }
            if (i && memcmp(frames[i-1],direct ? pixels : frames[i],sizeof pixels)) changes++;
        }
        assert(changes==STEPS && notes>0 && live);
        matched_notes=recorded;
        if (direct) {
            if (hub) tap(kButtonA); // Leave victory before exercising pause.
            direct_controls();
        }
        else {
            tap(kButtonB);
            assert(!live && !disabled);
        }
        event(&api,kEventTerminate,0);
        assert(!live && !handles && !disabled);
        dlclose(lib);
        printf("%s: %d changed frames\n",direct?"Direct":"Hub",changes);
    }
    free(frames);
    if (hub) {
        // A at frame 9 activates the shield. Verify both timers and first gate.
        assert(states[8][BOOST]==0 && states[9][BOOST]==36 && states[10][BOOST]==35);
        assert(states[8][RECHARGE]==0 && states[9][RECHARGE]==210 && states[10][RECHARGE]==209);
        assert(states[101][GATES]==0 && states[102][GATES]==1);
        const long long *lost=states[RESULTS], *fresh=states[RETRY];
        assert(states[STEPS][HULL]>0 && lost[HULL]==0 && lost[SCORE]>0 && lost[GATES]>0);
        // The final score and entire game state stay frozen until A.
        assert(lost[TICK]==787 && states[786][HULL]==1);
        for (int i=(int)lost[TICK];i<RESULTS;i++)
            assert(!memcmp(states[i],lost,sizeof states[0]));
        // The same cartridge restarts with the retry clock as its new seed.
        for (int j=0;j<FIELDS;j++) if (j!=GAP) assert(fresh[j]==states[0][j]);
        assert(fresh[HULL]==3 && fresh[TICK]==0 && fresh[SCORE]==0 && fresh[GATES]==0);
        assert(fresh[GAP]==73 && states[0][GAP]==108);
        assert(states[RETRY+1][Y_POS]==120 && states[RETRY+90][BOOST]==36);
        assert(states[FIRST][TICK]==102 && states[FIRST][GATES]==1);
        assert(states[FIRST][HULL]==3 && states[FIRST][SCORE]==20);
        for (int gate=0;gate<18;gate++) {
            int frame=RETRY+route[gate].tick;
            assert(states[frame-1][GATES]==gate && states[frame][GATES]==gate+1);
            assert(states[frame][HULL]==3);
        }
        // Streak awards 20..120 then caps at 120. All but gate one earn 50 extra.
        assert(states[VICTORY][TICK]==1916 && states[VICTORY][SCORE]==2710);
        assert(!memcmp(states[VICTORY],states[LAST],sizeof states[0]));
        printf("%d matching snapshots of %d Lua fields, loss at tick %lld, retry won 18/18 with 2710 points\n",
               LAST+1,FIELDS,lost[TICK]);
    }
    printf("%d matching frames with verified prompts, %d matching playNote calls\n",STEPS+1,matched_notes);
    return 0;
}

// Check the full top edge of the paddle, excluding the two side walls.
static void paddle_step(int angle_deg,PDButtons buttons_down,int center) {
    degrees=angle_deg;
    PDButtons pushed=buttons_down & ~held;
    held=buttons_down;
    tap(pushed);
    for (int x=4;x<396;x++) {
        int lit=!!(pixels[211*STRIDE+x/8] & (128>>(x%8)));
        if (lit!=(x>=center-33 && x<center+33)) {
            fprintf(stderr,"Paddle mismatch at x=%d, expected center %d (angle %d, held %d)\n",
                    x,center,angle_deg,(int)held);
            exit(1);
        }
    }
}

typedef int (*ReadField)(const char *,long long *);

static void check_field(ReadField read,int tick,const char *name,int expected) {
    long long value;
    if (!read(name,&value)) {
        fprintf(stderr,"Ricochet tick %d: missing or non-integral %s\n",tick,name);
        exit(1);
    }
    if (value!=expected) {
        fprintf(stderr,"Ricochet tick %d: %s=%lld, expected %d\n",tick,name,value,expected);
        exit(1);
    }
}

// Repeat the budget trace from the serve (tick 1), or leave the paddle centered.
static void ricochet_return(ReadField read,int catch_ball) {
    check_field(read,36,"y",94);
    check_field(read,36,"vy",3);
    check_field(read,36,"left",23);
    check_field(read,36,"lives",3);
    for (int tick=37;tick<=(catch_ball ? 74 : 85);tick++) {
        held=catch_ball && tick<=65 ? kButtonRight : 0;
        tap(held && tick==37 ? kButtonRight : 0);
        check_field(read,tick,"score",100);
        check_field(read,tick,"lives",tick>=84 ? 2 : 3);
        if (tick==72 || tick==73) {
            check_field(read,tick,"x",200+2*tick);
            check_field(read,tick,"paddle",catch_ball ? 345 : 200);
        }
        if (tick==85) {
            check_field(read,tick,"y",202);
            expect_prompt(148,130,"A LAUNCH",2);
        } else if (catch_ball && tick>=73) {
            check_field(read,tick,"vy",-3);
            check_field(read,tick,"y",tick==73 ? 204 : 201);
        } else {
            check_field(read,tick,"vy",3);
            check_field(read,tick,"y",94+3*(tick-36));
        }
    }
    expect_prompt(319,2,"000100",2);
}

static int ricochet_start(PlaydateAPI api,const char *module,int direct,int replay) {
    mounted=direct ? 0 : RICOCHET_ONLY;
    if (direct) api.file=NULL;
    callback=NULL;
    degrees=350;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr,"%s\n",dlerror());
        return 1;
    }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    assert(callback);
    if (!direct) tap(kButtonLeft);
    notes=0;
    now=980;
    tap(direct ? 0 : kButtonA);
    assert(live);
    expect_prompt(10,6,"RICOCHET",1);
    expect_prompt(148,130,"A LAUNCH",2);
    expect_prompt(319,2,"000000",2);
    if (direct) expect_prompt(348,229,"B PAUSE",1);
    else expect_prompt(139,230,"B   BACK TO CRANKHUB",1);

    // Each 20 degree step moves 27 pixels, including both zero crossings.
    paddle_step(350,0,200);
    paddle_step(10,0,227);
    paddle_step(350,0,200);
    for (int i=1;i<=7;i++) paddle_step((350+20*i)%360,0,i<6 ? 200+27*i : 360);
    // Hold beyond the left limit, then return to the original serve position.
    for (int i=1;i<=65;i++) paddle_step(130,kButtonLeft,i<64 ? 360-5*i : 40);
    for (int i=1;i<=32;i++) paddle_step(130,kButtonRight,40+5*i);
    paddle_step(130,0,200);
    tap(kButtonA);
    assert(notes==1 && last_note.hz==784);
    for (int i=0;i<35;i++) tap(0);
    expect_prompt(319,2,"000100",2);
    assert(notes==2 && last_note.hz==587);
    if (memory_log) {
        assert(memory_step==3);
        tap(kButtonB);
        assert(memory_step==5 && !live);
    }
    if (replay) {
        ReadField read=dlsym(lib,"game_value");
        assert(read);
        ricochet_return(read,replay>0);
        printf("Ricochet %s: %s, 100 points\n",direct ? "direct" : "hub",
               replay>0 ? "bounce at tick 73, 3 lives" : "miss at tick 84, 2 lives");
    }
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    printf("Ricochet %s: paddle wrap, both limits, launch and first brick (100 points) passed\n",
           direct ? "direct" : "hub");
    return 0;
}

// Start at the first frame of star two after the boosted catch. The HUD
// and note stream independently locate each catch and the next spawn.
