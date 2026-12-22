static int starter_steps(void) {
    for (int step=0;step<4;step++) {
        tap(starter_pressed(step) ? kButtonA : 0);
        if (!starter_pixels(pixels,step)) return 0;
    }
    puts("Starter direct: left, A moves right, release holds, A moves left");
    return 1;
}

static int bearing_steps(void) {
    degrees=0;
    tap(kButtonA);
    expect_prompt(330,12,"0000",2);
    assert(notes==0);
    tap(0);
    degrees=90;
    tap(kButtonA);
    expect_prompt(330,12,"0001",2);
    assert(notes==1 && last_note.hz==587);
    tap(kButtonB);
    expect_prompt(-1,126,"A TO LOCK",1);
    puts("Bearing replay: miss, lock, score, cue and manifest help passed");
    return 1;
}

static int relay_steps(void) {
    int hub=axis_path || library_case;
    degrees=0;
    tap(0);
    tap(kButtonA);
    expect_prompt(334,12,"000",3);
    assert(last_note.hz==110);
    degrees=90;
    for (int i=0;i<18;i++) tap(0);
    tap(kButtonA); // One tick too early.
    expect_prompt(308,158,"HOLD",2);
    expect_prompt(12,215,"TOO SOON   WAIT FOR FULL BARS",2);
    expect_prompt(334,12,"000",3);
    if (!hub) {
        tap(kButtonB);
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(308,158,"HOLD",2);
    }
    tap(0);
    expect_prompt(12,215,"FULL BARS   TAP A AGAIN",2);
    expect_prompt(334,12,"000",3);
    degrees=110;
    tap(0);
    expect_prompt(308,158,"TUNE",2);
    expect_prompt(12,215,"CRANK TO ARC   HOLD   A TO LOCK",1);

    const int bearings[]={90,225,356,90}; // Cross north, then replay the first lock.
    const char *scores[]={"100","200","300","100"};
    for (int i=0;i<4;i++) {
        if (i==2) {
            const int edges[]={353,7},outside[]={352,8};
            expect_prompt(339,39,"000",2);
            for (int j=0;j<2;j++) {
                degrees=edges[j];
                for (int tick=0;tick<20;tick++) tap(0);
                expect_prompt(308,158,"A LOCK",2);
                expect_prompt(339,186,j ? "007" : "353",2);
                degrees=outside[j];
                tap(kButtonA);
                expect_prompt(308,158,"TUNE",2);
                expect_prompt(334,12,"200",3);
            }
        }
        degrees=bearings[i];
        for (int tick=0;tick<19;tick++) tap(0);
        expect_prompt(308,158,"HOLD",2);
        tap(0);
        expect_prompt(308,158,"A LOCK",2);
        tap(kButtonA);
        expect_prompt(334,12,scores[i],3);
        assert(last_note.hz==(i==2 ? 1047 : 587));
        if (i==2) {
            expect_prompt(-1,78,"ALL CLEAR",3);
            expect_prompt(201,111,"000300",2);
            expect_prompt(-1,159,hub ? "A   RETRY     B   HUB" : "A   RETRY     B   HELP",1);
            tap(0);
            tap(kButtonA);
            expect_prompt(334,12,"000",3);
            expect_prompt(308,158,"TUNE",2);
        }
    }
    printf("%s Relay: early press, reset, three locks, 300 points, retry and first lock passed\n",
           hub ? "Hub" : "Direct");
    return 1;
}

static int sungrid_steps(void) {
    // At 90 degrees the cursor starts on the center lamp. Holding Left
    // must move once. Three identical edge pulses exhaust the first grid.
    tap(0);
    expect_prompt(14,14,"SUNGRID",3);
    held=kButtonLeft;
    tap(kButtonLeft);
    for (int t=0;t<10;t++) tap(0);
    held=0;
    tap(0);
    for (int i=0;i<3;i++) {
        tap(kButtonA);
        tap(0);
    }
    expect_prompt(81,218,"OUT OF PULSES   TRY THIS GRID AGAIN",1);
    // Zero-based row-major solutions. Cross north in both directions.
    const int route[][5]={{4},{0,8},{1,3,8},{0,2,4,7},{1,2,3,6,8}};
    for (int round=0;round<2;round++) {
        for (int level=0;level<5;level++) {
            char grid[]={ '1'+level,0 };
            expect_prompt(28,145,grid,3);
            int cell=4;
            for (int i=0;i<=level;i++) {
                int next=route[level][i];
                int steps=(next-cell+13)%9-4;
                degrees=((int)degrees+steps*40+360)%360;
                tap(0);
                tap(kButtonA);
                tap(0);
                cell=next;
            }
        }
        expect_prompt(-1,78,"ALL CLEAR",3);
        expect_prompt(201,111,round ? "000500" : "000460",2);
        tap(kButtonA);
        tap(0);
        expect_prompt(333,14,"000",3);
    }
    // Clear the first two grids using only discrete D-pad edges.
    tap(kButtonA);
    tap(0);
    const PDButtons moves[]={kButtonUp,kButtonLeft,kButtonA,kButtonUp,kButtonLeft,kButtonA};
    for (int i=0;i<6;i++) {
        held=moves[i];
        tap(held);
        held=0;
        tap(0);
    }
    expect_prompt(28,145,"3",3);
    expect_prompt(333,14,"200",3);
    if (axis_path || offline) {
        tap(kButtonB);
        assert(!live && !handles);
        tap(kButtonA);
        expect_prompt(28,145,"1",3);
    }
    printf("%s Sungrid: exhaustion, five grids, 460 and 500, retry and D-pad passed\n",
           offline ? "Offline Hub" : axis_path ? "Hub" : "Direct");
    return 1;
}

static int vertical_steps(void) {
    // The Lua probe draws dy + 1. Repeat held Up with no new press edge.
    const PDButtons buttons[]={kButtonUp,kButtonUp,kButtonDown,0,kButtonUp|kButtonDown};
    const char *digits[]={"0","0","2","1","1"};
    for (int i=0;i<5;i++) {
        PDButtons pushed=buttons[i] & ~held;
        held=buttons[i];
        tap(pushed);
        expect_prompt(20,20,digits[i],2);
    }
    held=0;
    tap(kButtonB);
    if (axis_path) {
        assert(!live && !handles);
        tap(kButtonA); // Reopen the selected cartridge from the library.
        assert(live);
        expect_prompt(20,20,"1",2);
    } else {
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(348,229,"B PAUSE",1);
        held=kButtonDown;
        tap(kButtonDown);
        expect_prompt(20,20,"2",2);
        held=0;
    }
    printf("%s: Up, held Up, Down, release, opposite directions and B passed\n",
           axis_path ? "Hub" : "Direct");
    return 1;
}

static char **preview_steps;

static int preview(void) {
    const char *host=axis_path ? "hub" : "direct";
    int tick=0;
    const PDButtons buttons[]={kButtonUp,kButtonDown,kButtonLeft,kButtonRight,kButtonA,kButtonB};
    const char *keys="UDLRAB";
    if (!live) return 0;
    for (int i=0;preview_steps[i];i++) {
        int count,angle;
        char input[6];
        if (sscanf(preview_steps[i],"%3d:%3d:%5s",&count,&angle,input)!=3 ||
            count<1 || count>150 || angle<0 || angle>359) return 0;
        PDButtons previous=held;
        held=0;
        for (int k=0;keys[k];k++) if (strchr(input,keys[k])) held|=buttons[k];
        degrees=angle;
        int before=notes;
        for (int j=0;j<count;j++) {
            tap(j ? 0 : held & ~previous);
            if (!live && !(axis_path && held==kButtonB)) return 0;
        }
        tick+=count;
        char name[64];
        snprintf(name,sizeof name,"%s-%04d.pbm",host,tick);
        FILE *image=fopen(name,"wb");
        if (!image) return 0;
        fprintf(image,"P4\n400 240\n");
        for (int y=0;y<HEIGHT;y++)
            for (int x=0;x<WIDTH/8;x++) fputc(~pixels[y*STRIDE+x]&255,image);
        int error=ferror(image);
        if (fclose(image) || error) return 0;
        printf("%s %s notes=%d last_hz=%.0f%s\n",name,preview_steps[i],notes-before,
               notes==before ? 0 : last_note.hz,held==kButtonB ? " navigation" : "");
    }
    return 1;
}

static int local_replay(PlaydateAPI api,const char *module,int (*steps)(void)) {
    mounted=axis_path!=NULL;
    if (!mounted) api.file=NULL;
    callback=NULL;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) { fprintf(stderr,"%s\n",dlerror()); return 1; }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    assert(callback);
    now=mounted && steps==preview ? 960 : 980; // Preview launches both hosts at 1000 ms.
    if (mounted) tap(kButtonLeft);
    tap(mounted ? kButtonA : 0);
    int ok=steps();
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    return !ok;
}

static void tempo_ramp(void) {
    static const int targets[]={305,8,226,69};
    static const char *scores[]={"000010","000060","000120","000190","000270"};
    static const char *stars[]={"02","03","04","05","06"};
    for (int i=0;i<4;i++) {
        int flight=i==3 ? 51 : 58;
        int prior=notes;
        for (int tick=1;tick<flight;tick++) {
            // Move at most four degrees per tick along the shorter arc.
            int delta=(targets[i]-(int)degrees+540)%360-180;
            int step=delta>4 ? 4 : delta< -4 ? -4 : delta;
            degrees=((int)degrees+step+360)%360;
            tap(0);
            assert(notes==prior);
        }
        expect_prompt(318,26,scores[i],2);
        tap(0);
        assert(notes==prior+1 && last_note.hz==587);
        expect_prompt(318,26,scores[i+1],2);
        for (int tick=0;tick<10;tick++) tap(0);
        expect_prompt(318,98,stars[i],2);
        tap(0);
        expect_prompt(318,98,stars[i+1],2);
    }
}

static int tempo_start(PlaydateAPI api,const char *module,int direct) {
    mounted=direct ? 0 : TEMPO_ONLY;
    if (direct) api.file=NULL;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr,"%s\n",dlerror());
        return 1;
    }
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    for (int boost=0;boost<=1;boost++) {
        callback=NULL;
        // Seed 1000 puts the first star at 61 degrees. A 40-degree offset
        // misses the normal 24-degree arc but fits inside the boosted 64.
        degrees=101;
        event(&api,kEventInit,0);
        assert(callback);
        if (!direct) tap(kButtonLeft);
        notes=0;
        now=980;
        tap(direct ? 0 : kButtonA);
        assert(live);
        expect_prompt(10,36,"RUSH",3);
        expect_prompt(318,98,"01",2);
        if (direct) expect_prompt(348,220,"B PAUSE",1);
        else expect_prompt(318,220,"B  HUB",1);
        for (int tick=1;tick<=57;tick++) tap(boost && tick==20 ? kButtonA : 0);
        assert(notes==boost && (!boost || last_note.hz==110));
        expect_prompt(318,26,"000000",2);
        tap(0);
        expect_prompt(318,26,boost ? "000010" : "000000",2);
        expect_prompt(11,160,boost ? "01" : "00",2);
        assert(notes==boost+1 && last_note.hz==(boost ? 587 : 82));
        for (int i=0;i<11;i++) tap(0);
        expect_prompt(318,98,"02",2);
        if (boost) tempo_ramp();
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
    }
    dlclose(lib);
    printf("Tempo %s: miss, boost, 58 to 51 ticks at star 5, 270 points passed\n",
           direct ? "direct" : "hub");
    return 0;
}

static void expect_wave(int wave) {
    // Blacktide renders its wave number in black on the white HUD.
    uint8_t expected[PIXELS_BYTES];
    canvas(expected,1);
    number(193,6,wave,1,1,0);
    // All five glyph columns fit in byte 24, bits 6 through 2.
    for (int y=6;y<13;y++)
        assert(!((pixels[y*STRIDE+24]^expected[y*STRIDE+24]) & 0x7c));
}

static int blacktide_replay(PlaydateAPI api,const char *direct) {
    const PDButtons square[]={kButtonRight,kButtonUp,kButtonLeft,kButtonDown};
    enum { PICK=WAVE_TICKS+10, END=PICK+11 };
    FILE *frames=tmpfile();
    assert(frames);
    for (int pass=0;pass<2;pass++) {
        if (pass) api.file=NULL;
        void *lib=dlopen(pass ? direct : "device/CrankHub.pdx/pdex.so",RTLD_NOW|RTLD_LOCAL);
        if (!lib) { fprintf(stderr,"%s\n",dlerror()); return 1; }
        int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
        assert(event);
        now=980;
        callback=NULL;
        notes=0;
        event(&api,kEventInit,0);
        assert(callback);
        for (int i=0;i<=END;i++) {
            degrees=(i*3)%360;
            PDButtons previous=held;
            held=i && i<=WAVE_TICKS ? square[((i-1)/40)%4] : 0;
            if (i==PICK) held=kButtonRight; // Rapid fire after the 200 ms guard.
            tap(!i && !pass ? kButtonA : held & ~previous);
            assert(live);
            if (i==0) expect_wave(1);
            if (i>=WAVE_TICKS && i<PICK) expect_prompt(-1,79,"PICK A REFIT",3);
            if (i==PICK) {
                expect_wave(2);
                assert(last_note.hz==784);
                notes=0;
            }
            // The first three shots move from ticks 1/7/13 to 1/6/11.
            if ((i>=1 && i<=13) || i>PICK) {
                int tick=i>PICK ? i-PICK : i;
                assert(notes==1+(tick-1)/(i>PICK ? 5 : 6) && last_note.hz==174);
            }
            if (!pass) {
                assert(fwrite(pixels,1,sizeof pixels,frames)==sizeof pixels);
            } else {
                uint8_t expected[PIXELS_BYTES];
                assert(fread(expected,1,sizeof expected,frames)==sizeof expected);
                if (memcmp(expected,pixels,sizeof pixels)) {
                    fprintf(stderr,"Blacktide frame %d differs\n",i);
                    return 1;
                }
            }
        }
        held=0;
        docked=1;
        tap(0);
        expect_prompt(-1,86,"PAUSED",4);
        docked=0;
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        rewind(frames);
    }
    fclose(frames);
    printf("Blacktide: %d identical frames, wave 2 rapid fire (6 to 5 ticks) and dock pause passed\n",END+1);
    return 0;
}
