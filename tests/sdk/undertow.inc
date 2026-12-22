// Feed both packaged modules the same controls. Strip only host navigation text.
static FILE *undertow_frames;

static void dive(int angle,PDButtons button,int hz,int ended) {
    degrees=angle;
    int before=notes;
    tap(button);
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

static int undertow_steps(void) {
    // At 103 degrees the centres are 16 pixels apart on tick 96. Also hit a wall.
    const int angles[]={103,0},ticks[]={96,92};
    for (int i=0;i<2;i++) {
        for (int t=1;t<ticks[i];t++) dive(angles[i],0,0,0);
        dive(angles[i],0,82,1);
        expect_prompt(-1,78,"SIGNAL LOST",3);
        expect_prompt(201,111,"000000",2);
        dive(90,kButtonA,0,0);
        expect_prompt(354,8,"000",2);
    }
    // A one-degree change leaves one pixel of clearance at the same tick.
    const int route[]={104,70,110,96};
    const char *scores[]={"150","300","450","600"};
    for (int i=0;i<4;i++) for (int t=1;t<=123;t++) {
        int won=i==3 && t==123;
        dive(route[i],0,won ? 1047 : t==102 ? 784 : 0,won);
        if (t==102) {
            expect_prompt(354,8,scores[i],2);
            expect_prompt(100,216,"CLOSE CALL +50",2);
        }
    }
    expect_prompt(-1,78,"ALL CLEAR",3);
    expect_prompt(201,111,"000600",2);
    dive(90,kButtonA,0,0);
    tap(kButtonB);
    if (axis_path) {
        assert(!live && !handles);
        tap(kButtonA);
        expect_prompt(354,8,"000",2);
    } else {
        expect_prompt(-1,78,"PAUSED",2);
        tap(0);
        tap(kButtonB);
        expect_prompt(354,8,"000",2);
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
    if (!failed) puts("Undertow: 683 matching gameplay frames, mine and wall hits, retries, four skims, 600 points and B passed");
    return failed;
}
