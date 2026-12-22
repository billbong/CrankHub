static void sail(PDButtons direction,int ticks) {
    held=direction;
    for (int i=0;i<ticks;i++) tap(0);
    held=0;
}

static void light(int angle,int hz) {
    degrees=angle;
    int before=notes;
    tap(kButtonA);
    assert(notes==before+1 && last_note.hz==hz);
}

static void harbor(void) {
    expect_prompt(10,8,"LANTERN",2);
    sail(kButtonRight,112);
    light(103,82);
    expect_prompt(12,219,"CRANK TO RING",2);
    light(102,784);
    expect_prompt(188,8,"0300",2);
    sail(kButtonRight,56);
    sail(kButtonDown,32);
    expect_prompt(188,8,"0400",2);
}

static void passage(void) {
    sail(kButtonUp,32);
    sail(kButtonRight,104);
    sail(kButtonDown,120);
    light(225,784);
    expect_prompt(188,8,"0700",2);
}

static void lighthouse(void) {
    sail(kButtonLeft,146);
    light(8,82);
    light(7,1047);
    expect_prompt(-1,78,"ALL CLEAR",3);
    expect_prompt(201,111,"001000",2);
}

static int lantern_steps(void) {
    harbor();
    passage();
    sail(kButtonLeft,70);
    lighthouse();
    tap(kButtonA);
    tap(0);
    expect_prompt(188,8,"0000",2);
    tap(kButtonB);
    if (axis_path) assert(!live);
    else expect_prompt(-1,78,"PAUSED",2);
    puts("Lantern: both channels, three bearing locks, cargo, 1000 points, retry and B passed");
    return 1;
}
