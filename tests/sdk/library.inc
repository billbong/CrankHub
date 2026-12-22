// Synthetic cabinets share a title, but each draws its own ID and revision.
static void probe_game(int id,int rev,int best) {
    char title[8],version[8];
    snprintf(title,sizeof title,"P%02d",id);
    snprintf(version,sizeof version,"%04d",rev);
    tap(kButtonA);
    assert(live);
    expect_prompt(10,10,title,2);
    expect_prompt(10,30,version,2);
    if (best) {
        docked=1;
        tap(0);
        expect_prompt(198,133,"000070",1);
        docked=0;
        tap(0);
    }
    if (id==19 && !best) {
        tap(0);
        tap(kButtonA);
    }
    tap(kButtonB);
    assert(!live && !handles);
}

static void probe_info(int id,int rev) {
    char label[16],version[8],path[64],size[24];
    snprintf(label,sizeof label,"PROBE%02d",id);
    snprintf(version,sizeof version,"%04d",rev);
    snprintf(path,sizeof path,"Cartridges/probe%02d-%d.crank",id,rev);
    FileStat st;
    assert(!pd_stat(path,&st));
    snprintf(size,sizeof size,"%u BYTES",st.size);
    tap(kButtonDown);
    expect_prompt(181,82,label,1);
    expect_prompt(215,99,version,1);
    expect_prompt(264,99,size,1);
}

static void refill(void) {
    const char *titles[]={"SUNGRID","SKYWIRE","RICOCHET"};
    tap(kButtonLeft);
    for (int i=0;i<3;i++) {
        tap(kButtonDown);
        expect_prompt(158,51,titles[i],3);
        tap(kButtonRight);
        tap(kButtonA);
    }
    assert(removals==3);
    tap(kButtonB);
    expect_prompt(-1,195,"GAMES 0 KIB / 32 MIB    SLOTS 0 / 20",1);
    tap(kButtonB);
    for (int sun=0;sun<=1;sun++) {
        game=sun ? "sungrid-1.crank" : "skywire-1.crank";
        tap(kButtonUp);
        tap(kButtonA);
        for (int i=0;i<20;i++) tap(0);
        if (sun) tap(kButtonDown); // First missing game is now Ricochet.
        tap(kButtonA);
        for (int i=0;i<50;i++) tap(0);
        assert(!active && opens==2+2*sun);
        tap(kButtonDown);
        expect_prompt(158,51,titles[1-sun],3);
        tap(kButtonB);
    }
    tap(kButtonB);
    expect_prompt(-1,195,"GAMES 6 KIB / 32 MIB    SLOTS 2 / 20",1);
}

static void library_steps(void) {
    if (!strcmp(library_case,"refill")) { refill(); return; }
    if (!strcmp(library_case,"reopen")) {
        tap(kButtonLeft);
        tap(kButtonA);
        expect_prompt(14,14,"SUNGRID",3);
        docked=1;
        tap(0);
        expect_prompt(198,133,"000500",1);
        tap(kButtonB);
        docked=0;
        tap(kButtonLeft);
        tap(kButtonA);
        assert(live && !opens);
        expect_prompt(333,6,"000000",1);
        tap(kButtonB);
        return;
    }
    int old=!strcmp(library_case,"old");
    if (old || !strcmp(library_case,"all")) {
        // Walk through all 22 cabinets, then cross the wrap with the crank.
        tap(kButtonRight);
        for (int i=0;i<20;i++) {
            int rev=i==19 ? (old ? 2 : 10) : 1;
            tap(kButtonRight);
            probe_info(i,rev);
            tap(kButtonB);
            probe_game(i,rev,i==19);
        }
        tap(0);
        degrees+=70;
        tap(0);
        expect_prompt(241,12,"LIBRARY",1);
        degrees-=70;
        tap(0);
        probe_info(19,old ? 2 : 10);
        assert(!opens);
        return;
    }
    if (!strcmp(library_case,"remove") || !strcmp(library_case,"middle")) {
        int middle=!strcmp(library_case,"middle");
        tap(kButtonLeft);
        if (middle) for (int i=0;i<10;i++) tap(kButtonLeft);
        probe_info(middle ? 9 : 19,middle ? 1 : 10);
        if (!middle) {
            FileStat a,b;
            assert(!pd_stat("Cartridges/probe19-2.crank",&a));
            assert(!pd_stat("Cartridges/probe19-10.crank",&b));
            char total[56];
            snprintf(total,sizeof total,"REMOVE ALL 2 COPIES / %u BYTES TOTAL",a.size+b.size);
            expect_prompt(-1,150,total,1);
        }
        tap(kButtonRight);
        tap(kButtonB);
        assert(!removals);
        tap(kButtonDown);
        tap(kButtonRight);
        tap(kButtonA);
        assert(removals==(middle ? 1 : 2));
        probe_info(middle ? 10 : 18,1);
        tap(kButtonB);
        probe_game(middle ? 10 : 18,1,0);
        assert(!opens);
        return;
    }
    tap(kButtonUp);
    tap(kButtonA);
    for (int i=0;i<30;i++) tap(0);
    assert(opens==1 && !active);
    if (!strcmp(library_case,"full")) {
        tap(kButtonA);
        tap(0);
        expect_prompt(-1,84,"ALL 20 GAME SLOTS FULL",2);
        assert(opens==1);
        return;
    }
    if (!strcmp(library_case,"stale")) {
        tap(kButtonUp);
        expect_prompt(-1,201,"LOCAL R0010   NEWER THAN CATALOG",1);
        tap(kButtonA);
        tap(0);
        assert(opens==1);
        return;
    }
    // Default to the only new or updated item on page four, then wrap.
    expect_prompt(321,20,"4",1);
    tap(kButtonDown);
    expect_prompt(321,20,"1",1);
    for (int i=1;i<=19;i++) {
        tap(kButtonDown);
        char page[]={'1'+i/6,0};
        expect_prompt(321,20,page,1);
    }
    int first=!strcmp(library_case,"first");
    if (!first && strcmp(library_case,"reinstall"))
        expect_prompt(-1,201,"LOCAL R0002   REPLACE OLD COPIES / KEEP SAVE",1);
    if (!strcmp(library_case,"cut")) interrupt=2;
    tap(kButtonA);
    for (int i=0;i<40;i++) tap(0);
    assert(opens==2 && !active);
    probe_info(19,first ? 2 : 10);
    tap(kButtonB);
    probe_game(19,first ? 2 : 10,!first);
}
