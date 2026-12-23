static enum accessReply offline_request(const char *host,int port,bool tls,const char *why,
                                        AccessRequestCallback *cb,void *context) {
    (void)host; (void)port; (void)tls; (void)why; (void)cb; (void)context;
    fail("Unexpected offline network permission request");
    return kAccessDeny;
}

static HTTPConnection *offline_connect(const char *host,int port,bool tls) {
    (void)host; (void)port; (void)tls;
    fail("Unexpected offline connection");
    return NULL;
}

static int save_reads,renames;
static int fault(const char *name) {
    return recovery && !strcmp(recovery,name);
}

static int offline_rename(const char *from,const char *to) {
    // Never rely on rename-over-existing for either game snapshots or receipts.
    if (library_case && !strncmp(to,"Saves/",6) && !access(to,F_OK)) {
        assert(!strcmp(to+strlen(to)-4,".sav"));
        errno=EEXIST;
        return -1;
    }
    if (library_case && !strncmp(to,"Evidence/",9) && !access(to,F_OK)) {
        fprintf(stderr,"Receipt already exists: %s\n",to);
        errno=EEXIST;
        return -1;
    }
    renames++;
    if ((fault("reset-fail") && !strstr(to,".bak")) || (fault("exit-retry") && renames<=2)) return -1;
    return pd_rename(from,to);
}

static SDFile *offline_open(const char *name,FileOptions mode) {
    if (!strncmp(name,"Saves/",6) && !(library_case && !strncmp(library_case,"builtin-",8))) assert(access("Evidence",F_OK)==0);
    if (catalog_case && (!strcmp(name,"Cartridges/.crankhub.part") || !strcmp(name,"Evidence/.index.part")))
        return fopen(name,mode==kFileWrite ? "wb" : "rb");
    if (!strncmp(name,"Cartridges/",11)) return open_file(name,mode);
    if (mode==kFileReadData && strstr(name,".sav") && !strstr(name,".bak")) {
        save_reads++;
        if (fault("read-error") || (fault("late-read") && save_reads==3)) return NULL;
    }
    if (fault("backup-read") && strstr(name,".bak")) return NULL;
    return pd_open(name,mode);
}
static int offline_read(SDFile *f,void *bytes,unsigned n) {
    if (f==usb) return read_game(f,bytes,n);
    int count=pd_read(f,bytes,n);
    // One successful-looking read returns a bad CRC from a healthy file.
    if (fault("unstable") && save_reads==1 && count>0 && ftell(f)==160)
        ((uint8_t *)bytes)[count-1]^=1;
    return count;
}
static int offline_close(SDFile *f) {
    return f==usb ? close_file(f) : pd_close(f);
}
static int offline_list(const char *path,void (*visit)(const char *,void *),void *ud,int hidden) {
    if (!strcmp(path,"Saves")) return pd_list(path,visit,ud,hidden);
    if (!hidden) return list_games(path,visit,ud,hidden);
    if (!strcmp(path,"Cartridges")) usage_scans++;
    DIR *dir=opendir(*path ? path : ".");
    if (!dir) return -1;
    struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (strcmp(entry->d_name,".") && strcmp(entry->d_name,"..")) visit(entry->d_name,ud);
    }
    return closedir(dir);
}

// In disposable libraries keep the removed bytes available for comparison.
static int removals;
static int offline_unlink(const char *path,int recursive) {
    assert(!recursive && !handles);
    if (library_case && strstr(path,".sav.undo")) return unlink(path);
    if (library_case && !strncmp(library_case,"replace-",8)) {
        assert(!strncmp(path,"Cartridges/",11) || !strncmp(path,"Saves/",6));
        return unlink(path);
    }
    if (library_case && !strncmp(library_case,"lock-",5)) {
        assert(strstr(path,"-lockmere.sav.") || !strcmp(path,"Cartridges/lockmere-2.crank"));
        return unlink(path);
    }
    if (library_case && !strncmp(library_case,"lamp",4)) {
        if (strcmp(path,"Cartridges/lantern-2.crank")==0) removals++;
        else assert(strstr(path,"-lantern.sav.a") || strstr(path,"-lantern.sav.b"));
        return unlink(path);
    }
    if (library_case && !strcmp(library_case,"ray")) {
        assert(!strcmp(path,"Cartridges/raydash-2.crank") && !removals++);
        return unlink(path);
    }
    if (library_case && !strcmp(library_case,"refill")) {
        static const char *paths[]={"Cartridges/sungrid-1.crank","Cartridges/skywire-1.crank",
                                    "Cartridges/ricochet-1.crank","Cartridges/sungrid-2.crank",
                                    "Cartridges/skywire-2.crank","Cartridges/ricochet-2.crank"};
        if (strcmp(path,"Cartridges/.crankhub.part") && strcmp(path,"Evidence/.index.part")) {
            assert(removals<3 && !strcmp(path,paths[removals+(!strcmp(game,"skywire-2.crank") ? 3 : 0)]));
            removals++;
        }
        return unlink(path);
    }
    if (library_case) {
        assert(!strcmp(path,!strcmp(library_case,"middle") ? "Cartridges/probe09-1.crank" :
                      removals ? "Cartridges/probe19-10.crank" : "Cartridges/probe19-2.crank"));
        removals++;
        if (!strcmp(library_case,"deny")) return -1;
        return unlink(path);
    }
    if (catalog_case) {
        assert(!strcmp(path,"Cartridges/ricochet-1.crank"));
        return unlink(path);
    }
    if (relay_stage) {
        char expected[48];
        snprintf(expected,sizeof expected,"Cartridges/relay-%d.crank",++removals);
        assert(!strcmp(path,expected));
        return unlink(path);
    }
    assert(manage_case && !removals);
    assert(!strcmp(path,revision==1 ? "Cartridges/ricochet-1.crank" : "Cartridges/skywire-1.crank"));
    removals++;
    if (!strcmp(manage_case,"denied")) return -1;
    assert(access("held-package",F_OK)!=0);
    return rename(path,"held-package");
}

static void game_list(void) {
    tap(kButtonB);
    tap(kButtonA);
    expect_prompt(-1,12,"MANAGE GAMES",2);
}

static void show_details(void) {
    game_list();
    tap(kButtonA);
    expect_prompt(-1,12,"GAME INFO",2);
}

static void close_details(void) {
    tap(kButtonB);
    tap(kButtonB);
    tap(kButtonB);
    expect_prompt(241,12,"LIBRARY",1);
}

static void manage_replay(int count) {
    const char *title=relay_stage ? "RELAY" : count==1 ? "RICOCHET" : "SKYWIRE";
    tap(kButtonA);
    expect_prompt(-1,12,"REMOVE GAME",2);
    expect_prompt(158,51,title,3);
    expect_prompt(181,82,title,1);
    expect_prompt(215,99,relay_stage ? "0003" : "0001",1);
    expect_prompt(-1,127,"SAVES AND BACKUPS STAY",2);
    tap(kButtonA); // Default KEEP
    expect_prompt(-1,12,"GAME INFO",2);
    tap(kButtonA);
    tap(kButtonRight);
    tap(kButtonB);
    expect_prompt(-1,12,"GAME INFO",2);
    assert(!removals && opened==count+1 && !renames);
    if (!strcmp(manage_case,"cancel")) return;
    tap(kButtonA);
    tap(kButtonRight);
    broken=!strcmp(manage_case,"unreadable") ? 2 : 0;
    tap(kButtonA);
    int rejected=broken || !strcmp(manage_case,"changed");
    assert(removals==(relay_stage ? count : !rejected));
    if (rejected || !strcmp(manage_case,"denied")) {
        expect_prompt(142,110,"REMOVAL FAILED",2);
        tap(kButtonB);
        expect_prompt(241,12,"LIBRARY",1);
        return;
    }
    assert(opened==2*count+1); // Discovery, inspection, recheck and survivor scan.
    expect_prompt(-1,12,"MANAGE GAMES",2);
    if (count==1 || relay_stage) {
        expect_prompt(-1,96,"NO INSTALLED GAMES",2);
        return;
    }
    tap(kButtonA);
    expect_prompt(158,51,"RICOCHET",3);
    expect_prompt(215,99,"0001",1);
    close_details();
    tap(kButtonA);
    assert(live);
    expect_prompt(148,130,"A LAUNCH",2);
    docked=1;
    tap(0);
    expect_prompt(198,133,"000100",1);
    tap(kButtonB);
}

#include "library.inc"

static int offline_replay(PlaydateAPI api,const char *module,int records) {
    struct playdate_http http={.requestAccess=offline_request,.newConnection=offline_connect};
    struct playdate_network network={.http=catalog_case ? &catalog_http : &http};
    api.network=&network;
    struct playdate_file disk=mock;
    disk.open=offline_open;
    if (manage_case || catalog_case || library_case) disk.unlink=offline_unlink;
    disk.rename=offline_rename;
    disk.read=offline_read;
    disk.close=offline_close;
    disk.listfiles=offline_list;
    api.file=&disk;
    offline=mounted=1;
    now=0;
    void *lib=dlopen(module,RTLD_NOW|RTLD_LOCAL);
    assert(lib);
    int (*event)(PlaydateAPI *,PDSystemEvent,uint32_t)=dlsym(lib,"eventHandlerShim");
    assert(event);
    event(&api,kEventInit,0);
    if (library_case) {
        library_steps(&api);
        event(&api,kEventTerminate,0);
        assert(!live && !handles && !active);
        dlclose(lib);
        return 0;
    }
    if (sungrid_offline) {
        assert(opened==1);
        tap(kButtonLeft);
        tap(kButtonA);
        assert(live && sungrid_steps());
        event(&api,kEventTerminate,0);
        assert(!live && !handles && !opens);
        dlclose(lib);
        return 0;
    }
    if (catalog_case && !strcmp(catalog_case,"recover-old")) {
        tap(kButtonLeft);
        tap(kButtonA);
        expect_prompt(-1,185,"BACKUP KEPT   NEW SAVE",2);
        tap(kButtonB);
        assert(!opens && !live);
        event(&api,kEventTerminate,0);
        dlclose(lib);
        return 0;
    }
    if (usage_line || catalog_case) {
        if (usage_line) {
            for (int i=1;i<=2;i++) {
                tap(kButtonB);
                for (int j=0;j<10;j++) tap(0);
                expect_prompt(-1,195,usage_line,1);
                assert(usage_scans==i && !opens);
                tap(kButtonB);
            }
        } else {
            tap(kButtonUp);
            assert(!opens);
            tap(kButtonA);
            for (int i=0;i<20;i++) tap(0);
            assert(opens==1 && !active);
            if (!strcmp(catalog_case,"blocked") || archive_ref) {
                expect_prompt(-1,102,"SIDELOAD THE LATEST CRANKHUB",2);
                tap(kButtonB);
                if (archive_ref) {
                    expect_prompt(-1,201,"HIGHEST COMPATIBLE VERSION / NEWER ON LATEST HUB",1);
                    tap(kButtonA);
                    for (int i=0;i<50;i++) tap(0);
                    assert(opens==2 && !active);
                    leave_catalog();
                    show_details();
                    expect_prompt(215,99,"0002",1);
                    if (!strcmp(catalog_case,"backup-fail")) {
                        expect_prompt(-1,138,"SAVE UNAVAILABLE  S01",2);
                        assert(renames==2); // Only receipt and game publication.
                    }
                    close_details();
                    fail_rename=!strcmp(catalog_case,"backup-fail");
                    tap(kButtonA);
                    expect_prompt(148,130,"A LAUNCH",2);
                    if (fail_rename) expect_prompt(308,188,"S01",1);
                    tap(kButtonB);
                } else {
                    expect_prompt(-1,201,"SIDELOAD LATEST CRANKHUB TO PLAY",1);
                    tap(kButtonA);
                    expect_prompt(-1,102,"SIDELOAD THE LATEST CRANKHUB",2);
                    tap(kButtonA);
                    tap(kButtonB);
                    tap(kButtonB);
                    assert(opens==1 && !active);
                }
            } else if (!strcmp(catalog_case,"modified")) {
                expect_prompt(-1,84,"CATALOG NOT VERIFIED",2);
                tap(kButtonB);
                assert(opens==1 && !active);
            } else if (!strcmp(catalog_case,"public")) {
                int sun=!strncmp(game,"sungrid-",8);
                tap(kButtonDown); // Skywire -> Ricochet
                if (sun) tap(kButtonDown);
                tap(kButtonA);
                for (int i=0;i<50;i++) tap(0);
                assert(opens==2 && !active && opened==1);
                leave_catalog();
                tap(kButtonA);
                assert(live);
                if (sun) expect_prompt(14,14,"SUNGRID",3);
                else expect_prompt(148,130,"A LAUNCH",2);
                tap(kButtonB);
            }
            int retry=!strcmp(catalog_case,"retry");
            int update=!strcmp(catalog_case,"update");
            if (!strcmp(catalog_case,"cancel") || !strcmp(catalog_case,"exit") ||
                !strcmp(catalog_case,"back") || retry) {
                expect_prompt(-1,201,"LOCAL R0001   REPLACE OLD COPIES / KEEP SAVE",1);
                mode=PARTIAL;
                tap(kButtonA);
                tap(0);
                tap(0);
                assert(active && opens==2 && cursor>0 && cursor<size && http_closed);
                if (!strcmp(catalog_case,"exit")) {
                    event(&api,kEventTerminate,0);
                    assert(!active && !live && !handles);
                    dlclose(lib);
                    return 0;
                }
                if (strcmp(catalog_case,"cancel")) {
                    http_closed((HTTPConnection *)&active);
                    for (int i=0;i<60;i++) tap(0);
                    assert(!active && opens==2);
                    expect_prompt(-1,71,"RICOCHET R0002",2);
                    expect_prompt(-1,110,"INCOMPLETE RESPONSE",2);
                    expect_prompt(-1,224,"A  RETRY    B  LIST",1);
                }
                if (retry) {
                    tap(kButtonA);
                    tap(0);
                    assert(active && opens==3 && cursor==0);
                    tap(0);
                    now+=46000;
                    tap(0);
                    expect_prompt(-1,110,"REQUEST TIMED OUT",2);
                    assert(!active && opens==3);
                    mode=NORMAL;
                } else {
                    tap(kButtonB);
                    assert(!active && opens==2);
                    leave_catalog();
                    tap(kButtonLeft);
                    show_details();
                    expect_prompt(215,99,"0001",1);
                }
            }
            if (update || retry) {
                if (retry) expect_prompt(-1,153,"RETRY FROM THE START",1);
                else expect_prompt(-1,201,"LOCAL R0001   REPLACE OLD COPIES / KEEP SAVE",1);
                tap(kButtonA);
                for (int i=0;i<80;i++) tap(0);
                assert(opens==(retry ? 4 : 2) && !active);
                leave_catalog();
                show_details();
                expect_prompt(215,99,"0002",1);
                expect_prompt(-1,138,"SAVE R0001",2);
                close_details();
                tap(kButtonA);
                expect_prompt(148,130,"A LAUNCH",2);
                docked=1;
                tap(0);
                expect_prompt(198,133,"000100",1);
                tap(kButtonB);
            } else if (!strcmp(catalog_case,"installed")) {
                expect_prompt(-1,201,"LOCAL R0002   IN LIBRARY",1);
                tap(kButtonA);
                tap(0);
                assert(opens==1 && !active);
            } else if (!strcmp(catalog_case,"older")) {
                expect_prompt(-1,201,"LOCAL R0002   NEWER THAN CATALOG",1);
                tap(kButtonA);
                tap(0);
                tap(kButtonB);
                assert(opens==1);
            }
        }
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        return 0;
    }
    int count=replaced_game ? 1 : revision ? revision : 2;
    assert(callback && opened==count && !handles && !live);
    tap(kButtonLeft);
    if (manage_case) {
        tap(kButtonDown);
        expect_prompt(241,12,"LIBRARY",1);
        show_details();
        for (int i=0;i<80;i++) tap(0);
        // Waking the device must disarm a pending removal.
        tap(kButtonA);
        tap(kButtonRight);
        event(&api,kEventResume,0);
        tap(kButtonA);
        assert(!removals);
        expect_prompt(-1,12,"GAME INFO",2);
        manage_replay(count);
        event(&api,kEventTerminate,0);
        assert(!handles && !live);
        dlclose(lib);
        return 0;
    }
    if (!revision) tap(kButtonLeft); // Ricochet sorts before Skywire.
    tap(kButtonA);
    assert(live && opened==count+1);
    if (recovery && !fault("exit-retry")) {
        if (fault("reset") || fault("empty")) {
            if (fault("reset")) expect_prompt(-1,185,"BACKUP KEPT   NEW SAVE",2);
            docked=1;
            tap(0);
            expect_prompt(198,133,"000000",1);
        } else {
            expect_prompt(105,185,"SAVE UNAVAILABLE",2);
        }
        tap(kButtonB);
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        return 0;
    }
    if (shorten || fail_rename) expect_prompt(105,185,"SAVE UNAVAILABLE",2);
    if (records) {
        docked=1;
        tap(0);
        expect_prompt(198,133,relay_stage && !strcmp(relay_stage,"restored") ? "000200" : "000100",1);
        docked=0;
        tap(0);
    }
    if (relay_stage) {
        // Rename failure also exercises the no-replace fallback.
        int failures=full_at==SPACE_RENAME ? 2 : 1;
        int resumed=!strcmp(relay_stage,"wake");
        int retry=resumed || !strcmp(relay_stage,"retry");
        int win=retry || !strcmp(relay_stage,"full") || !strcmp(relay_stage,"win");
        int resume=win || !strcmp(relay_stage,"resume");
        int base=!strcmp(relay_stage,"base") || !strcmp(relay_stage,"restored");
        shorten=!strcmp(relay_stage,"short");
        tap(0);
        if (base) expect_prompt(12,215,"UP TO RESUME AT BASE",1);
        else if (resume) expect_prompt(12,215,"UP TO RESUME AT SHIP",1);
        else expect_prompt(12,215,"CRANK TO ARC   HOLD   A TO LOCK",1);
        held=kButtonUp;
        tap(kButtonUp);
        held=0;
        expect_prompt(334,12,"000",3);
        degrees=base ? 356 : resume ? 225 : 90;
        for (int tick=0;tick<20;tick++) tap(0);
        expect_prompt(308,158,"A LOCK",2);
        tap(kButtonA);
        if (base) expect_prompt(201,111,"000100",2);
        else expect_prompt(334,12,"100",3);
        if (win) {
            degrees=356;
            for (int tick=0;tick<20;tick++) tap(0);
            expect_prompt(308,158,"A LOCK",2);
            assert(!space_errors);
            tap(kButtonA);
            expect_prompt(201,111,"000200",2);
            if (full_at) {
                assert(space_errors==failures);
                expect_prompt(105,185,"SAVE UNAVAILABLE",2);
                if (retry) full_at=SPACE_OK;
                if (resumed) {
                    int previous=renames;
                    event(&api,kEventResume,0);
                    assert(renames==previous+1);
                }
            }
        }
        tap(kButtonB);
        if (win) assert(space_errors==failures*(retry ? 1 : full_at ? 2 : 0));
        if (shorten || full_at) expect_prompt(105,185,"SAVE UNAVAILABLE",2);
        event(&api,kEventTerminate,0);
        assert(!live && !handles);
        dlclose(lib);
        printf("Relay %d %s: locked %s via menu\n",revision,relay_stage,base ? "BASE" : resume ? "SHIP" : "BUOY");
        return 0;
    }
    expect_prompt(148,130,"A LAUNCH",2);
    tap(0);
    tap(kButtonA);
    for (int tick=0;tick<35;tick++) tap(0);
    expect_prompt(319,2,"000100",2);
    tap(kButtonB);
    assert(!live);
    if (revision) {
        event(&api,kEventTerminate,0);
        assert(!handles);
        dlclose(lib);
        if (fault("exit-retry")) assert(renames==3); // Direct and fallback failed, exit retried.
        printf("Offline menu: Ricochet %d scored 100, prior BEST checked=%d\n",revision,records);
        return 0;
    }
    tap(kButtonRight);
    degrees=0;
    now=980;
    tap(kButtonA);
    assert(live && opened==4);
    // Shield the first gate from outside its target for exactly 20 points.
    for (int tick=1;tick<=102;tick++) tap(tick==90 ? kButtonA : 0);
    expect_prompt(333,6,"000020",1);
    if (records) {
        docked=1;
        tap(0);
        expect_prompt(198,133,"000020",1);
    }
    tap(kButtonB);
    event(&api,kEventTerminate,0);
    assert(!live && !handles);
    dlclose(lib);
    puts("Fresh offline hub: Ricochet 100, Skywire 20, no HTTP access");
    return 0;
}
