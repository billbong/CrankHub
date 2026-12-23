static void leave_catalog(void) { tap(kButtonB); tap(kButtonB); }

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
    show_details();
    expect_prompt(181,82,label,1);
    expect_prompt(215,99,version,1);
    expect_prompt(264,99,size,1);
}

static void refill(void) {
    int updated=!strcmp(game,"skywire-2.crank");
    const char *titles[]={"SUNGRID","SKYWIRE","RICOCHET"};
    tap(kButtonLeft);
    game_list();
    for (int i=0;i<3;i++) {
        tap(kButtonA);
        expect_prompt(158,51,titles[i],3);
        tap(kButtonA);
        tap(kButtonRight);
        tap(kButtonA);
    }
    assert(removals==3);
    tap(kButtonB);
    expect_prompt(-1,195,"GAMES 0 KIB / 32 MIB    SLOTS 0 / 20",1);
    expect_prompt(-1,208,"32768 KIB FREE",1);
    tap(kButtonB);
    for (int sun=0;sun<=1;sun++) {
        game=updated ? (sun ? "sungrid-2.crank" : "skywire-2.crank") :
                       (sun ? "sungrid-1.crank" : "skywire-1.crank");
        tap(kButtonUp);
        tap(kButtonA);
        for (int i=0;i<20;i++) tap(0);
        if (sun) tap(kButtonDown); // First missing game is now Ricochet.
        tap(kButtonA);
        for (int i=0;i<160;i++) tap(0);
        assert(!active && opens==2+2*sun);
        leave_catalog();
        show_details();
        expect_prompt(158,51,titles[1-sun],3);
        close_details();
    }
    tap(kButtonB);
    expect_prompt(-1,195,updated ? "GAMES 8 KIB / 32 MIB    SLOTS 2 / 20" : "GAMES 6 KIB / 32 MIB    SLOTS 2 / 20",1);
    expect_prompt(-1,208,updated ? "32759 KIB FREE" : "32761 KIB FREE",1);
}

static void ocean_replay(int resume) {
    if (!resume) {
        tap(kButtonUp);
        tap(kButtonA);
        for (int i=0;i<20;i++) tap(0);
        for (int i=0;i<3;i++) tap(kButtonDown); // Fourth game.
        tap(kButtonA);
        for (int i=0;i<65;i++) tap(0);
        assert(opens==2 && !active && opened==1);
        leave_catalog();
        tap(kButtonA);
        expect_prompt(10,8,"SHELF",2);
        for (int gate=0;gate<12;gate++) {
            degrees=route_depths[gate];
            for (int t=0;t<(gate<8 ? 123 : 93);t++) tap(0);
        }
        expect_prompt(-1,78,"ALL CLEAR",3);
        expect_prompt(201,111,"001800",2);
        tap(kButtonB);
        return;
    }
    tap(kButtonLeft);
    show_details();
    expect_prompt(-1,138,"SAVE R0003",2);
    expect_prompt(-1,165,"BEST 001800    MILESTONE 2",1);
    assert(!renames && save_reads==1);
    close_details();
    tap(kButtonA);
    docked=1;
    tap(0);
    expect_prompt(198,133,"001800",1);
    docked=0;
    tap(0);
    tap(0);
    expect_prompt(36,218,"UP TO RESUME AT ABYSS",1);
    held=kButtonUp;
    tap(kButtonUp);
    held=0;
    expect_prompt(10,8,"ABYSS",2);
    expect_prompt(134,8,"09",2);
    // Pulse through the centre on gates 9 and 12, recharge with two skims.
    for (int i=8;i<12;i++) {
        int pulse=i==8 || i==11;
        degrees=i==8 ? 122 : i==11 ? 87 : route_depths[i];
        for (int t=i==8 ? 2 : 1;t<=93;t++) {
            tap(t==50 ? kButtonA : 0);
            if (t==50 && pulse) expect_prompt(84,218,"MINE CLEARED   WATCH THE WALLS",1);
            if (t==78 && !pulse) expect_prompt(100,216,"CLOSE CALL +50",2);
        }
    }
    expect_prompt(201,111,"000500",2);
    tap(kButtonB);
    assert(!opens);
}

static void install_row(int row) {
    tap(kButtonUp);
    tap(kButtonA);
    for (int i=0;i<20;i++) tap(0);
    for (int i=0;i<row;i++) tap(kButtonDown);
    tap(kButtonA);
    for (int i=0;i<160;i++) tap(0);
    assert(!active);
    leave_catalog();
}

static void ray_record(void) {
    int before=renames;
    show_details();
    expect_prompt(158,51,"RAYDASH",3);
    expect_prompt(-1,138,"SAVE R0002",2);
    expect_prompt(-1,165,"BEST 003200    MILESTONE 5",1);
    assert(renames==before);
}

#include "lantern_save.inc"

// Source selection must work without touching SDK audio, files or networking.
// Use inaccessible pages to catch even a table lookup before confirmation.
static void local_picker(PlaydateAPI *api) {
    PlaydateAPI saved=*api;
    void *guard=mmap(NULL,4096,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(guard!=MAP_FAILED);
    api->network=guard;
    api->file=guard;
    api->sound=guard;
    tap(kButtonUp);
    expect_prompt(-1,156,"CHOOSE A CATALOG",1);
    tap(kButtonDown);
    expect_prompt(55,74,"GITHUB   /   HTTPS",2);
    tap(kButtonUp);
    expect_prompt(55,109,"DOCKER   /   LAN",2);
    tap(kButtonB);
    expect_prompt(241,12,"LIBRARY",1);
    *api=saved;
    assert(!munmap(guard,4096));
}

static void batch_replay(int probes) {
    limited=1;
    tap(kButtonUp);
    tap(kButtonA);
    for (int i=0;i<30;i++) tap(0);
    assert(opens==1 && !active);
    if (probes) {
        tap(kButtonA);
        for (int i=0;i<40;i++) tap(0);
        expect_prompt(-1,201,"LOCAL R0001   IN LIBRARY",1);
        expect_prompt(24,23,"01",1);
        tap(kButtonLeft); // An installed row cannot be marked or fetched again.
        tap(kButtonA);
        assert(opens==2 && !active);
        tap(kButtonDown);
        tap(kButtonLeft);
        for (int i=0;i<6;i++) tap(kButtonDown);
        tap(kButtonLeft);
        expect_prompt(26,23,"02",1);
        tap(kButtonA);
        for (int i=0;i<90;i++) tap(0);
        assert(opens==4 && !active);
        expect_prompt(321,20,"2",1);
        expect_prompt(24,23,"02",1);
        tap(kButtonRight);
        expect_prompt(26,23,"17",1);
        tap(kButtonRight);
        expect_prompt(24,23,"02",1);
        tap(kButtonRight);
        tap(kButtonA);
        tap(0);
        for (int i=0;i<30 && active;i++) tap(0);
        assert(!active && opens==5);
        mode=PARTIAL;
        for (int i=0;i<10 && !active;i++) tap(0);
        tap(0);
        assert(active && opens==6 && cursor);
        expect_prompt(-1,50,"2 / 17    PROBE",1);
        tap(kButtonB);
        assert(!active);
        expect_prompt(26,23,"16",1);
        mode=NORMAL;
    } else tap(kButtonRight);
    tap(kButtonA);
    for (int i=0;i<1000;i++) tap(0);
    assert(!active && !handles && opens==(probes ? 22 : 9));
    expect_prompt(24,23,probes ? "16" : "08",1);
    tap(kButtonRight);
    tap(kButtonA);
    for (int i=0;i<10;i++) tap(0);
    assert(!active && opens==(probes ? 22 : 9) && index_requests==1 && !*batch);
    leave_catalog();
    tap(kButtonA);
    assert(live);
    tap(kButtonB);
}

static void library_steps(PlaydateAPI *api) {
    if (!strcmp(library_case,"multi") || !strcmp(library_case,"replace-batch")) {
        batch=game;
        batch_replay(!strcmp(library_case,"multi"));
        return;
    }
    if (!strcmp(library_case,"replace-all")) {
        limited=1;
        install_row(0);
        assert(opens==2 && !handles);
        tap(kButtonA);
        assert(live);
        if (!strncmp(game,"raydash-",8)) constellations(0);
        else if (!strncmp(game,"lockmere-",9)) {
            if (!strcmp(game,"lockmere-1.crank")) first_lock();
            else {
                tap(0);
                expect_prompt(10,5,"VAULT",2);
                second_lock();
                well();
            }
        } else for (int i=0;i<12;i++) tap(0);
        tap(kButtonB);
        assert(!live);
        return;
    }
    if (!strcmp(library_case,"replace-offline")) {
        limited=1;
        assert(opened==8);
        for (int i=0;i<8;i++) {
            tap(kButtonLeft);
            tap(kButtonA);
            assert(live);
            for (int j=0;j<20;j++) tap(0);
            tap(kButtonB);
        }
        assert(!opens);
        return;
    }
    if (!strncmp(library_case,"builtin-",8)) {
        limited=1;
        int fresh=!strcmp(library_case,"builtin-play");
        tap(kButtonRight);
        now=980;
        tap(kButtonA);
        if (fresh) {
            unsigned seed=(1000u*1664525u+1013904223u)&0x7fffffffu;
            degrees=(55+(seed>>8)%250)%360;
            held=kButtonUp;
            for (int i=0;i<84;i++) tap(0);
            held=0;
            expect_prompt(318,26,"000070",2);
        }
        docked=1;
        tap(0);
        expect_prompt(198,133,"000070",1);
        tap(kButtonB);
        docked=0;
        tap(kButtonLeft);
        now=980;
        tap(kButtonA);
        if (fresh) {
            for (int i=0;i<300;i++) {
                degrees=(i*5)%360;
                tap(i==0 || i==180 ? kButtonA : 0);
            }
        }
        docked=1;
        tap(0);
        expect_prompt(166,121,"BEST",1);
        tap(kButtonB);
        assert(!opens);
        return;
    }
    if (!strncmp(library_case,"lock-",5)) {
        limited=1;
        int first=!strcmp(library_case,"lock-first");
        if (first) install_row(7);
        else if (!strcmp(library_case,"lock-upgrade")) install_row(0);
        else tap(kButtonLeft);
        tap(kButtonA);
        tap(0);
        if (first) first_lock();
        else if (!strcmp(library_case,"lock-return")) second_lock();
        else if (!strcmp(library_case,"lock-end")) well();
        else {
            expect_prompt(10,5,"VAULT",2);
            expect_prompt(207,5,"0300",2);
        }
        tap(kButtonB);
        show_details();
        expect_prompt(158,51,"LOCKMERE",3);
        return;
    }
    if (!strncmp(library_case,"after-",6)) {
        limited=1;
        int first=!strcmp(library_case,"after-ray");
        if (first) {
            assert(opened==5);
            tap(kButtonRight);
            tap(kButtonRight);
            tap(kButtonA);
            constellations(0);
            tap(kButtonB);
        } else assert(opened==8);
        stress_http=1;
        // First request immediately after leaving Raydash or a cold start.
        // Vary peer close timing, including inside get() and the final read().
        for (int i=0;i<4;i++) {
            tap(kButtonUp);
            tap(kButtonA);
            expect_prompt(-1,75,"CONNECTING",2);
            tap(0);
            expect_prompt(-1,75,"GETTING CATALOG",2);
            for (int j=0;j<20 && active && cursor<size;j++) tap(0);
            tap(0);
            expect_prompt(-1,75,"CHECKING CATALOG",2);
            assert(!active && !handles && opens==i+1);
            tap(0);
            expect_prompt(260,80,"INSTALLED",1);
            tap(kButtonB);
            tap(kButtonB);
        }
        for (int i=0;i<32;i++) {
            local_picker(api);
            assert(opens==4);
            tap(kButtonRight);
        }
        if (first) {
            install_row(0); // First missing entry, Lantern.
            game="relay-4.crank";
            install_row(0); // Now Relay on the second page.
            game="lockmere-2.crank";
            install_row(0);
            assert(opens==10);
        }
        tap(kButtonUp);
        tap(kButtonA);
        for (int i=0;i<20;i++) tap(0);
        expect_prompt(260,80,"INSTALLED",1);
        tap(kButtonUp);
        expect_prompt(321,20,"2",1);
        tap(kButtonB);
        tap(kButtonB);
        assert(!active && !handles && opens==(first ? 11 : 5));
        return;
    }
    if (!strncmp(library_case,"stack-",6)) {
        limited=1;
        if (!strcmp(library_case,"stack-install")) {
            install_row(0);
            assert(opens==2 && opened==1 && !handles);
            return;
        }
        int mixed=!strcmp(library_case,"stack-mixed");
        if (mixed) {
            install_row(0); // Skywire joins an existing Lantern save.
            assert(opens==2 && !handles);
        } else tap(kButtonLeft);
        int before=renames;
        for (int i=0;i<16;i++) {
            show_details();
            expect_prompt(158,51,"SKYWIRE",3);
            expect_prompt(-1,138,"NO SAVE YET",2);
            close_details();
            if (mixed) {
                tap(kButtonLeft);
                show_details();
                expect_prompt(158,51,"LANTERN",3);
                expect_prompt(-1,138,"SAVE R0002  FORMAT 1",2);
                expect_prompt(-1,165,"BEST 000700    MILESTONE 2",1);
                close_details();
                tap(kButtonRight);
            }
        }
        assert(opens==(mixed ? 2 : 0) && renames==before && !removals);
        return;
    }
    if (!strcmp(library_case,"relay-install")) {
        install_row(6);
        tap(kButtonA);
        assert(live && relay_steps());
        tap(kButtonB);
        assert(opens==2 && !live);
        return;
    }
    if (!strcmp(library_case,"relay-offline")) {
        tap(kButtonLeft);
        show_details();
        expect_prompt(-1,138,"SAVE R0004",2);
        expect_prompt(-1,165,"BEST 000300    MILESTONE 2",1);
        close_details();
        tap(kButtonA);
        tap(0);
        expect_prompt(12,215,"UP TO RESUME AT BASE",1);
        held=kButtonUp;
        degrees=353;
        tap(kButtonUp);
        held=0;
        for (int tick=1;tick<20;tick++) tap(0);
        expect_prompt(308,158,"A LOCK",2);
        degrees=7;
        tap(kButtonA);
        expect_prompt(201,111,"000100",2);
        tap(kButtonB);
        assert(!opens && !live);
        return;
    }
    if (!strncmp(library_case,"lamp",4)) { lantern_save(); return; }
    if (!strcmp(library_case,"ray")) {
        install_row(4);
        tap(kButtonA);
        constellations(0);
        tap(kButtonB);
        ray_record();
        tap(kButtonA);
        tap(kButtonRight);
        tap(kButtonA);
        expect_prompt(-1,96,"NO INSTALLED GAMES",2);
        tap(kButtonB);
        tap(kButtonB);
        install_row(4);
        ray_record();
        assert(opens==4 && removals==1);
        return;
    }
    if (!strcmp(library_case,"stars")) {
        tap(kButtonLeft);
        ray_record();
        close_details();
        tap(kButtonA);
        tap(0);
        expect_prompt(60,216,"UP  RESUME MAP",1);
        held=kButtonUp;
        tap(kButtonUp);
        held=0;
        constellations(5);
        tap(kButtonB);
        assert(!opens && !renames);
        return;
    }
    if (!strcmp(library_case,"dive") || !strcmp(library_case,"resume")) {
        ocean_replay(!strcmp(library_case,"resume"));
        return;
    }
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
    if (!strcmp(library_case,"restart-save")) {
        tap(kButtonLeft);
        probe_game(19,10,1);
        return;
    }
    int old=!strcmp(library_case,"old");
    if (old || !strcmp(library_case,"all")) {
        // Enter from a built-in. Visit every list page, then wrap both ways.
        game_list();
        for (int i=0;i<20;i++) {
            char id[16];
            snprintf(id,sizeof id,"PROBE%02d",i);
            tap(kButtonA);
            expect_prompt(181,82,id,1);
            tap(kButtonB);
            tap(kButtonDown);
        }
        tap(kButtonUp);
        tap(kButtonA);
        expect_prompt(181,82,"PROBE19",1);
        assert(!renames && !removals && !opens);
        close_details();
        // Walk through all 22 cabinets, then cross the wrap with the crank.
        tap(kButtonRight);
        for (int i=0;i<20;i++) {
            int rev=i==19 ? (old ? 2 : 10) : 1;
            tap(kButtonRight);
            probe_info(i,rev);
            if (i!=19) expect_prompt(-1,138,"SAVE NOT VERIFIED",2);
            close_details();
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
        tap(kButtonA);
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
        tap(kButtonA);
        tap(kButtonRight);
        tap(kButtonA);
        assert(removals==(middle ? 1 : 2));
        tap(kButtonB);
        tap(kButtonB);
        probe_info(middle ? 10 : 18,1);
        close_details();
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
        tap(kButtonB);
        tap(kButtonRight);
        tap(kButtonA);
        expect_prompt(-1,84,"NOT ENOUGH FREE SLOTS",2);
        tap(kButtonB);
        expect_prompt(26,23,"01",1);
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
    leave_catalog();
    probe_info(19,first ? 2 : 10);
    if (first) {
        expect_prompt(-1,138,"NO SAVE YET",2);
        assert(access("Saves",F_OK)!=0);
    }
    close_details();
    if (!strcmp(library_case,"save-cut")) interrupt=2;
    probe_game(19,first ? 2 : 10,!first);
}
