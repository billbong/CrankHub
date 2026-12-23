// Cross both locks, stop at each portal and bring the pearl to the well.
static void first_lock(void) {
    expect_prompt(10,5,"WELL",2);
    sail(kButtonRight,40);
    sail(kButtonUp,40);
    sail(kButtonDown,40);
    sail(kButtonRight,36);
    light(77,82);
    light(90,784);
    sail(kButtonRight,84);
    sail(kButtonUp,40);
    light(0,110);
    sail(kButtonDown,40);
    sail(kButtonRight,32);
    light(0,784);
    expect_prompt(10,5,"VAULT",2);
    expect_prompt(207,5,"0300",2);
}

static void second_lock(void) {
    expect_prompt(10,5,"VAULT",2);
    sail(kButtonDown,48);
    sail(kButtonRight,16);
    light(0,110);
    sail(kButtonUp,8);
    sail(kButtonRight,68);
    light(180,784);
    sail(kButtonRight,92);
    expect_prompt(207,5,"0600",2);
    sail(kButtonLeft,176);
    sail(kButtonUp,40);
    light(0,784);
    expect_prompt(10,5,"WELL",2);
}

static void well(void) {
    sail(kButtonLeft,192);
    light(0,1047);
    expect_prompt(201,111,"001000",2);
}

static int lockmere_steps(void) {
    first_lock();
    sail(kButtonDown,48);
    sail(kButtonRight,16);
    light(0,110);
    sail(kButtonUp,88);
    light(0,784);
    expect_prompt(10,5,"GALLERY",2);
    sail(kButtonRight,192);
    expect_prompt(207,5,"0800",2);
    sail(kButtonLeft,192);
    light(0,784);
    sail(kButtonDown,80);
    sail(kButtonRight,68);
    light(180,784);
    sail(kButtonRight,92);
    expect_prompt(207,5,"1000",2);
    sail(kButtonLeft,176);
    sail(kButtonUp,40);
    light(0,784);
    sail(kButtonLeft,192);
    light(0,1047);
    expect_prompt(201,111,"001400",2);
    tap(kButtonA);
    tap(0);
    expect_prompt(207,5,"0000",2);
    return 1;
}
