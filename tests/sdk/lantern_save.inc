static void lantern_save(void) {
    if (!strcmp(library_case,"lamp")) {
        install_row(5);
        tap(kButtonA);
        harbor();
        tap(kButtonB);
        show_details();
        expect_prompt(-1,138,"SAVE R0001  FORMAT 1",2);
        expect_prompt(-1,165,"BEST 000400    MILESTONE 1",1);
        tap(kButtonA);
        tap(kButtonRight);
        tap(kButtonA);
        expect_prompt(-1,96,"NO INSTALLED GAMES",2);
        tap(kButtonB);
        tap(kButtonB);
        install_row(5);
        assert(opens==4 && removals==1);
        return;
    }
    tap(kButtonLeft);
    if (!strcmp(library_case,"lamp-upgrade")) install_row(0);
    if (!strcmp(library_case,"lamp-full")) full_at=SPACE_WRITE;
    if (!strcmp(library_case,"lamp-cut")) interrupt=1;
    tap(kButtonA);
    tap(0);
    if (!strcmp(library_case,"lamp-next")) {
        expect_prompt(188,8,"0400",2);
        passage();
    } else if (!strcmp(library_case,"lamp-upgrade")) {
        expect_prompt(-1,185,"BACKUP KEPT   NEW SAVE",2);
        expect_prompt(188,8,"0000",2);
        tap(kButtonB);
        show_details();
        expect_prompt(-1,138,"SAVE R0002  FORMAT 2",2);
        expect_prompt(-1,165,"BEST 000700    MILESTONE 2",1);
        return;
    } else if (!strcmp(library_case,"lamp-repair")) {
        expect_prompt(-1,185,"PREVIOUS SAVE RESTORED",2);
        expect_prompt(188,8,"0700",2);
        sail(kButtonLeft,216);
        light(0,1047);
        expect_prompt(201,111,"001000",2);
    } else if (!strcmp(library_case,"lamp-end")) {
        expect_prompt(188,8,"0700",2);
        lighthouse();
    } else {
        expect_prompt(188,8,"0700",2);
        sail(kButtonLeft,70);
        docked=1;
        tap(0);
        for (int i=0;i<40;i++) tap(0);
        if (full_at) expect_prompt(308,188,"S01",1);
        else assert(renames==1);
    }
    tap(kButtonB);
    assert(!opens && !live);
}
