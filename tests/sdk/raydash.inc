// The same control sequence runs against a downloaded, USB and embedded game.
static void dash(int angle,int cue) {
    degrees=angle;
    tap(0);
    int before=notes;
    tap(kButtonA);
    assert(live && notes==before+1 && last_note.hz==cue);
}

static void constellations(int first) {
    const int aim[][6]={
        {90}, {90,0,90}, {45,90,135}, {270,225,270,45},
        {45,135,135,45,270}, {45,135,90,45,270,270}
    };
    const int lengths[]={1,3,3,4,5,6};
    for (int i=first;i<6;i++) {
        char number[]={'1'+i,0};
        expect_prompt(149,8,number,2);
        for (int j=0;j<lengths[i];j++) dash(aim[i][j],j+1==lengths[i] ? 784 : 587);
        expect_prompt(125,214,"MAP COMPLETE",2);
        for (int t=0;t<32;t++) tap(0);
    }
    expect_prompt(-1,78,"ALL CLEAR",3);
    expect_prompt(201,111,first==5 ? "000900" : "003200",2);
}

static int raydash_steps(void) {
    expect_prompt(10,8,"RAYDASH",2);
    dash(270,82); // Both endpoints clear, mine halfway through.
    expect_prompt(89,214,"MINE   TRY AGAIN",2);
    for (int t=0;t<42;t++) tap(0);
    dash(0,174);
    dash(180,82);
    expect_prompt(96,214,"OUT OF CHARGE",2);
    for (int t=0;t<42;t++) tap(0);
    constellations(0);
    tap(kButtonA);
    expect_prompt(338,8,"0000",2);
    tap(kButtonB);
    if (axis_path) assert(!live);
    else expect_prompt(-1,78,"PAUSED",2);
    puts("Raydash: crossed mine, exhausted charge, cleared six maps for 3200 and retried");
    return 1;
}
