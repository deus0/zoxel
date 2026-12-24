// tst: land_lift, terrain_land_lift alone (heights/fun/land.c), no world: a LandMap's height lifted to blocks
//  - the sea's land (under terrain_land_open_sea) lifts under the surface, the highest land over it
//  - over 255 steps of land the lift never goes down
//  - twice as tall a world lifts twice as far
//  - run: bash bsh/tst.sh land_lift
static byte zox_tst_land_lift_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_land_lift_check(ecs* world) {
    (void) world;
    const byte vertical = render_distance_y;
    render_distance_y = 4;
    int dry = 0, down = 0;
    for (int land = 0; land < 256; land++) {
        dry += land < terrain_land_open_sea && terrain_land_lift(land) >= 0;
        down += land && terrain_land_lift(land) < terrain_land_lift(land - 1);
    }
    zox_tst_check(!dry, "[%i] of the sea's lands lift at or over the surface", dry);
    zox_tst_check(!down, "the lift went down [%i] times as the land went up", down);
    const float lift = terrain_land_lift(255);
    zox_tst_check(lift > 0, "the highest land lifts [%f]", lift);
    render_distance_y = 8;
    zox_tst_check(terrain_land_lift(255) == lift * 2, "a world twice as tall lifts [%f], not twice [%f]", terrain_land_lift(255), lift);
    render_distance_y = vertical;
}
