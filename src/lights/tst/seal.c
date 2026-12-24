// tst: light_seal, smooth_seal_light gives a face into a door's part the darkest open light round it, else its middle's own
//  - light 9 everywhere but its middle [1][1] of 7, open[] says which pass light
//  - nothing open: the middle's own 7; only the middle open: still 7, it never leaks through itself
//  - an open cell gives its light; with two open the darkest of the open ones
//  - a dark cell that isn't open changes nothing
//  - run: bash bsh/tst.sh light_seal
static void zox_tst_light_seal_check(ecs* world) {
    (void) world;
    byte light[3][3], open[3][3];
    for (byte x = 0; x < 3; x++) for (byte y = 0; y < 3; y++) {
        light[x][y] = 9;
        open[x][y] = 0;
    }
    light[1][1] = 7;
    zox_tst_check(smooth_seal_light(light, open) == 7, "nothing open gave [%i], not the middle's own 7",
        smooth_seal_light(light, open));
    open[1][1] = 1;
    zox_tst_check(smooth_seal_light(light, open) == 7, "only the middle open gave [%i], not 7",
        smooth_seal_light(light, open));
    light[0][0] = 5;
    open[0][0] = 1;
    zox_tst_check(smooth_seal_light(light, open) == 5, "one open cell gave [%i], not its light 5",
        smooth_seal_light(light, open));
    light[2][1] = 3;
    open[2][1] = 1;
    zox_tst_check(smooth_seal_light(light, open) == 3, "two open cells gave [%i], not the darkest 3",
        smooth_seal_light(light, open));
    light[0][2] = 0;
    zox_tst_check(smooth_seal_light(light, open) == 3, "a dark cell that isn't open changed it to [%i]",
        smooth_seal_light(light, open));
}

static byte zox_tst_light_seal_ready(ecs* world) {
    (void) world;
    return 1;
}
