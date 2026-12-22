// One process-local SDK mock per replay. Keep the fixture state private
// to this translation unit and the actual Hub in a dynamically loaded module.
#include "mock.inc"
#include "showcases.inc"
#include "local.inc"
#include "undertow.inc"
#include "offline.inc"

int main(int argc,char **argv) {
    struct playdate_sys sys = {.realloc=realloc, .formatString=format, .error=fail,
        .getReduceFlashing=reduce_flashing, .isCrankDocked=is_docked, .getCrankAngle=angle, .setCrankSoundsDisabled=mute,
        .getButtonState=buttons, .getCurrentTimeMilliseconds=milliseconds,
        .setUpdateCallback=install, .logToConsole=logline,
        .getElapsedTime=timer, .resetElapsedTime=reset_timer};
    struct playdate_display display = {.setRefreshRate=refresh};
    struct playdate_graphics gfx = {.clear=clear, .loadFont=load, .setFont=font,
        .drawText=draw, .getFrame=get_frame, .markUpdatedRows=mark};
    struct playdate_file files = {.open=open_file, .write=write_csv, .close=close_file,
        .read=read_game,.mkdir=folder,.listfiles=list_games};
    struct playdate_sound_synth synth = {.newSynth=make_synth,.freeSynth=free_synth,
        .setWaveform=waveform,.playNote=note};
    struct playdate_sound sound = {.synth=&synth};
    PlaydateAPI api = {.sound=&sound,.system=&sys, .display=&display, .graphics=&gfx, .file=&files};
    if (argc>=5 && argc<=12 && !strcmp(argv[1],"--preview")) {
        if (strcmp(argv[2],"-")) {
            axis_path=argv[2];
            axis_name=strrchr(axis_path,'/');
            axis_name=axis_name ? axis_name+1 : axis_path;
        }
        preview_steps=argv+4;
        return local_replay(api,argv[3],preview);
    }
    if (argc==4 && !strcmp(argv[1],"--undertow")) return undertow_replay(api,argv[2],argv[3]);
    if (argc==3 && !strcmp(argv[1],"--blacktide")) return blacktide_replay(api,argv[2]);
    if ((argc==5 || argc==6) && !strcmp(argv[1],"--relay-save")) {
        revision=atoi(argv[3]);
        relay_stage=argv[4];
        if (argc==6) {
            if (!strcmp(argv[5],"single")) replaced_game=1;
            else if (!strcmp(argv[5],"open")) full_at=SPACE_OPEN;
            else if (!strcmp(argv[5],"write")) full_at=SPACE_WRITE;
            else if (!strcmp(argv[5],"flush")) full_at=SPACE_FLUSH;
            else if (!strcmp(argv[5],"rename")) full_at=SPACE_RENAME;
            else return 1;
        }

        return offline_replay(api,argv[2],revision>1 && strcmp(relay_stage,"legacy"));
    }
    if (argc==6 && !strcmp(argv[1],"--library")) {
        library_case=argv[3];
        if (strcmp(argv[4],"-")) {
            catalog_case="library";
            feed_dir=argv[4];
            game=argv[5];
        }
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--usage")) {
        usage_line=argv[3];
        return offline_replay(api,argv[2],0);
    }
    if (argc==3 && !strcmp(argv[1],"--sungrid-offline")) {
        sungrid_offline=1;
        return offline_replay(api,argv[2],0);
    }
    if (argc==5 && !strcmp(argv[1],"--public")) {
        feed_dir=argv[3];
        catalog_case="public";
        game=argv[4];
        return offline_replay(api,argv[2],0);
    }
    if ((argc==5 || argc==6) && !strcmp(argv[1],"--catalog")) {
        if (argc==6) archive_ref=argv[5];
        feed_dir=argv[3];
        catalog_case=argv[4];
        game="ricochet-2.crank";
        revision=2;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--manage")) {
        manage_case=argv[3];
        if (!strcmp(manage_case,"relay")) {
            revision=3;
            relay_stage="manage";
        } else if (!strcmp(manage_case,"last")) revision=1;
        else if (strcmp(manage_case,"cancel") && strcmp(manage_case,"changed") && strcmp(manage_case,"denied") &&
                 strcmp(manage_case,"unreadable") && strcmp(manage_case,"remove")) return 1;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--recovery")) {
        revision=2;
        recovery=argv[3];
        shorten=fault("short-backup");
        fail_rename=fault("backup-fail");
        if (fault("disk-full")) full_at=SPACE_WRITE;
        return offline_replay(api,argv[2],0);
    }
    if (argc==4 && !strcmp(argv[1],"--revision")) {
        shorten=!strcmp(argv[3],"short-save");
        fail_rename=!strcmp(argv[3],"failed-rename");
        if (shorten || fail_rename) {
            revision=2;
            return offline_replay(api,argv[2],0);
        }
        replaced_game=!strcmp(argv[3],"replaced");
        revision=replaced_game || !strcmp(argv[3],"updated") ? 2 : 1;
        return offline_replay(api,argv[2],strcmp(argv[3],"first")!=0);
    }
    if (argc==3 && (!strcmp(argv[1],"--offline") || !strcmp(argv[1],"--records")))
        return offline_replay(api,argv[2],!strcmp(argv[1],"--records"));
    if (argc==4 && (!strcmp(argv[1],"--dpad") || !strcmp(argv[1],"--relay") || !strcmp(argv[1],"--sungrid"))) {
        int (*steps)(void)=!strcmp(argv[1],"--sungrid") ? sungrid_steps :
                           !strcmp(argv[1],"--relay") ? relay_steps : vertical_steps;
        axis_path=argv[2];
        axis_name=strrchr(axis_path,'/');
        axis_name=axis_name ? axis_name+1 : axis_path;
        if (local_replay(api,"device/CrankHub.pdx/pdex.so",steps)) return 1;
        axis_path=NULL;
        return local_replay(api,argv[3],steps);
    }
    if (argc==3 && !strcmp(argv[1],"--starter")) return local_replay(api,argv[2],starter_steps);
    if (argc==3 && !strcmp(argv[1],"--bearing")) return local_replay(api,argv[2],bearing_steps);
    if (argc==3 && !strcmp(argv[1],"--tempo")) {
        if (tempo_start(api,"device/CrankHub.pdx/pdex.so",0)) return 1;
        return tempo_start(api,argv[2],1);
    }
    if (argc==3 && !strcmp(argv[1],"--lua-memory")) {
        memory_log=1;
        return ricochet_start(api,argv[2],0,0);
    }
    if (argc==3 && !strcmp(argv[1],"--ricochet")) {
        if (ricochet_start(api,"device/CrankHub.pdx/pdex.so",0,0)) return 1;
        return ricochet_start(api,argv[2],1,0);
    }
    if (argc==4 && !strcmp(argv[1],"--ricochet-state")) {
        for (int direct=0;direct<=1;direct++) {
            if (ricochet_start(api,argv[2+direct],direct,1)) return 1;
            if (ricochet_start(api,argv[2+direct],direct,-1)) return 1;
        }
        return 0;
    }
    if (argc==3 && !strcmp(argv[1],"--skywire")) return skywire_replay(api,NULL,argv[2]);
    if (argc==4 && !strcmp(argv[1],"--skywire-state")) return skywire_replay(api,argv[2],argv[3]);
    if (argc!=1) return 2;
    void *lib = dlopen("./device/CrankHub.pdx/pdex.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    int (*event)(PlaydateAPI *, PDSystemEvent, uint32_t) = dlsym(lib, "eventHandlerShim");
    assert(event);
    event(&api, kEventInit, 0);
    assert(callback(NULL) == 1);
    docked = 1;
    tap(kButtonA);
    uint8_t paused[PIXELS_BYTES];
    memcpy(paused,pixels,sizeof pixels);
    for (int i=0;i<60;i++) assert(callback(NULL) == 1);
    assert(live && disabled && !notes && !memcmp(paused,pixels,sizeof pixels));
    docked = 0;
    held = kButtonRight;
    for (int i=0;i<80;i++) assert(callback(NULL) == 1);
    assert(notes && memcmp(paused,pixels,sizeof pixels));
    held = 0;
    docked = 1;
    tap(kButtonB);
    assert(!live && !disabled);
    // Seed 17, stationary north-facing pilot loses in wave one.
    // Simulate 25 FPS, including a clock wrap and a long OS pause.
    docked = 0;
    degrees = 0;
    interval = 40;
    now = 17u-interval;
    tap(kButtonA);
    for (int i=0;i<400;i++) {
        if (i==50) {
            now += 10000;
            event(&api, kEventResume, 0);
        }
        assert(callback(NULL) == 1);
    }
    expect_digit(103,2); expect_digit(109,5);
    expect_digit(201,2); expect_digit(207,5);
    expect_digit(293,0); expect_digit(299,0); expect_digit(305,4); expect_digit(311,0);
    interval = 20;
    notes = 0;
    tap(kButtonA);
    assert(callback(NULL) == 1 && notes);
    event(&api, kEventTerminate, 0);
    assert(!live && !disabled);
    // Check platform resources on repeated game switches, even mid-play.
    event(&api, kEventInit, 0);
    for (int i=0;i<100;i++) {
        tap(kButtonRight);
        tap(kButtonA);
        assert(disabled && live);
        for (int j=0;j<12;j++) assert(callback(NULL)==1);
        tap(kButtonB);
        assert(!disabled && !live);
    }
    event(&api,kEventTerminate,0);
    // Discovery is deterministic, ignores invalid names and runs no game code.
    mounted=1;
    event(&api,kEventInit,0);
    assert(opened==2 && !handles && !live);
    tap(kButtonLeft);
    tap(kButtonA);
    assert(disabled && live && opened==3 && !handles);
    for (int i=0;i<120;i++) assert(callback(NULL)==1);
    tap(kButtonB);
    assert(!live && !disabled);
    tap(kButtonLeft);
    tap(kButtonA);
    assert(disabled && live && opened==4 && !handles);
    tap(kButtonB);
    // Loss of media and I/O errors must return to the same usable library.
    for (broken=1;broken<=2;broken++) {
        tap(kButtonA);
        assert(!live && !disabled && !handles);
        tap(kButtonB);
    }
    broken=0;
    tap(kButtonA);
    assert(live && disabled);
    event(&api,kEventTerminate,0);
    assert(!live && !disabled && !handles);
    mounted=0;
    // Abort mid-Lua, then complete a normal run and one with a short write.
    event(&api, kEventInit, 0);
    benchmarks();
    for (int i = 0; i < 700; i++) assert(callback(NULL) == 1);
    event(&api, kEventTerminate, 0);
    assert(logs == 2 && !closed);
    logs = 0;
    for (int pass = 1; pass <= 2; pass++) {
        failure = pass == 2;
        event(&api, kEventInit, 0);
        assert(callback);
        benchmarks();
        int count = MODES * (WARMUP + SAMPLES) / 4 + AI_MODES * (ARENA_WARMUP + ARENA_SAMPLES);
        for (int i = 0; i < count; i++) assert(callback(NULL) == 1);
        press = kButtonA;
        assert(callback(NULL) == 1);
        assert(callback(NULL) == 0 && ok == pass * (MODES + AI_MODES) && logs == pass * (MODES + AI_MODES));
        assert(closed == pass && done == pass && lines == (failure ? 3 : MODES + AI_MODES + 1));
        event(&api, kEventTerminate, 0);
    }
    dlclose(lib);
    puts("Packaged Linux module passed twice with mock SDK callbacks");
}
