// tst: map_marker_edge, a place off the map put on its edge, the way it is (map_marker_fit, sys/marker.c)
//  - the view 100 by 100, the marker 10 by 10: the marker's middle stays 45 from the view's middle (the view's half is
//    50, the marker's 5), within 0.01
//  - on or inside the map it stays; off it, the same direction only nearer: (10, 10) and (0, 0) stay, (90, 0) is (45, 0),
//    (0, -90) is (0, -45), (90, 45) is (45, 22.5)
//  - run: bash bsh/tst.sh map_marker_edge
static byte zox_tst_map_marker_edge_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_map_marker_edge_check(ecs* world) {
    (void) world;
    const int2 view_size = { 100, 100 }, marker_size = { 10, 10 };
    const float2 inside = map_marker_fit((float2) { 10, 10 }, view_size, marker_size);
    zox_tst_check(fabsf(inside.x - 10) < 0.01f && fabsf(inside.y - 10) < 0.01f,
        "the middle stayed at [%.3f %.3f], not 10 10", inside.x, inside.y);
    const float2 origin = map_marker_fit((float2) { 0, 0 }, view_size, marker_size);
    zox_tst_check(origin.x == 0 && origin.y == 0, "the middle didn't stay at the middle, it is at [%.3f %.3f]",
        origin.x, origin.y);
    const float2 east = map_marker_fit((float2) { 90, 0 }, view_size, marker_size);
    zox_tst_check(fabsf(east.x - 45) < 0.01f && fabsf(east.y) < 0.01f,
        "(90, 0) fit to [%.3f %.3f], not 45 0", east.x, east.y);
    const float2 south = map_marker_fit((float2) { 0, -90 }, view_size, marker_size);
    zox_tst_check(fabsf(south.x) < 0.01f && fabsf(south.y + 45) < 0.01f,
        "(0, -90) fit to [%.3f %.3f], not 0 -45", south.x, south.y);
    const float2 corner = map_marker_fit((float2) { 90, 45 }, view_size, marker_size);
    zox_tst_check(fabsf(corner.x - 45) < 0.01f && fabsf(corner.y - 22.5f) < 0.01f,
        "(90, 45) fit to [%.3f %.3f], not 45 22.5", corner.x, corner.y);
}
