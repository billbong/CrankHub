// Feed both packaged modules the same controls. Strip only host navigation text.
static FILE *undertow_frames;

static void dive(int angle,PDButtons button,int hz,int ended) {
    degrees=angle;
    int before=notes;
    tap(button);
    if (!live || notes!=before+(hz!=0)) fprintf(stderr,"Dive at %u angle %d expected %d Hz got %g\n",now,angle,hz,last_note.hz);
    assert(live && notes==before+(hz!=0));
    if (hz) assert(last_note.hz==hz);
    if (ended) expect_prompt(-1,159,axis_path ? "A   RETRY     B   HUB" : "A   RETRY     B   HELP",1);

    uint8_t frame[PIXELS_BYTES];
    memcpy(frame,pixels,sizeof frame);
    if (ended) memset(frame+159*STRIDE,0,7*STRIDE);
    for (int y=229;y<238;y++) {
        frame[y*STRIDE+43]&=0xf0;
        memset(frame+y*STRIDE+44,0,6);
    }
    if (axis_path) assert(fwrite(frame,1,sizeof frame,undertow_frames)==sizeof frame);
    else {
        uint8_t expected[PIXELS_BYTES];
        assert(fread(expected,1,sizeof expected,undertow_frames)==sizeof expected);
        if (memcmp(expected,frame,sizeof frame)) {
            fprintf(stderr,"Undertow frame mismatch at %u ms\n",now);
            exit(1);
        }
    }
}

static const int route_depths[]={104,70,110,96,79,103,96,87,106,74,126,71};

static int undertow_steps(void) {
    // At 103 degrees the centres are 16 pixels apart on tick 96. Also hit a wall.
    const int angles[]={103,0},ticks[]={96,92};
    for (int i=0;i<2;i++) {
        for (int t=1;t<ticks[i];t++) dive(angles[i],0,0,0);
        dive(angles[i],0,82,1);
        expect_prompt(-1,78,"SIGNAL LOST",3);
        expect_prompt(201,111,"000000",2);
        dive(90,kButtonA,0,0);
        expect_prompt(342,8,"0000",2);
    }
    // A one-degree change leaves one pixel of clearance at the same tick.
    for (int i=0;i<12;i++) for (int t=1;t<=(i<8 ? 123 : 93);t++) {
        int won=i==11 && t==93, award=t==(i<8 ? 102 : 78);
        dive(route_depths[i],0,won ? 1047 : award ? 784 : 0,won);
        if (award) {
            char score[8];
            snprintf(score,sizeof score,"%04d",(i+1)*150);
            expect_prompt(342,8,score,2);
            expect_prompt(100,216,"CLOSE CALL +50",2);
        }
    }
    expect_prompt(-1,78,"ALL CLEAR",3);
    expect_prompt(201,111,"001800",2);
    dive(90,kButtonA,0,0);
    tap(kButtonB);
    if (axis_path) {
        assert(!live && !handles);
        tap(kButtonA);
        expect_prompt(342,8,"0000",2);
    } else {
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(342,8,"0000",2);
    }
    return 1;
}

static int undertow_replay(PlaydateAPI api,const char *path,const char *direct) {
    undertow_frames=tmpfile();
    assert(undertow_frames);
    axis_path=path;
    axis_name=strrchr(path,'/');
    axis_name=axis_name ? axis_name+1 : path;
    int failed=local_replay(api,"device/CrankHub.pdx/pdex.so",undertow_steps);
    if (!failed) {
        rewind(undertow_frames);
        axis_path=NULL;
        failed=local_replay(api,direct,undertow_steps);
        assert(fgetc(undertow_frames)==EOF && !ferror(undertow_frames));
    }
    fclose(undertow_frames);
    if (!failed) puts("Undertow: matching gameplay frames, mine and wall hits, retries, twelve skims, 1800 points and B passed");
    return failed;
}
