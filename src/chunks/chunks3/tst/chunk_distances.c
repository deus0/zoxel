// tst: chunk_distances, the pure distances (fun/lods.c): how far a camera is from a chunk, the most axis apart
//  - a chunk at the camera is 0; one along each axis is 1, not 3: the distance is the most apart, not their sum
//  - a negative side counts as far as a positive one: (-2,-3,-4) from (0,0,0) is 4, and (-2,-7,-5) by xz is 5,
//    its 7 down not counted
//  - height counts for get_camera_chunk_distance and not for get_camera_chunk_distance_xz: a chunk at (0,5,0) is 5
//    and 0 from (0,0,0)
//  - run: bash bsh/tst.sh chunk_distances
static void zox_tst_chunk_distances_check(ecs* world) {
    (void) world;
    const int3 home = { 0, 0, 0 };
    zox_tst_check(get_camera_chunk_distance(home, home) == 0, "a chunk at the camera gave [%i], not 0",
        get_camera_chunk_distance(home, home));
    zox_tst_check(get_camera_chunk_distance(home, (int3) { 1, 1, 1 }) == 1, "a chunk one along each axis gave [%i], not 1",
        get_camera_chunk_distance(home, (int3) { 1, 1, 1 }));
    zox_tst_check(get_camera_chunk_distance(home, (int3) { -2, -3, -4 }) == 4, "a chunk at (-2,-3,-4) gave [%i], not 4",
        get_camera_chunk_distance(home, (int3) { -2, -3, -4 }));
    zox_tst_check(get_camera_chunk_distance(home, (int3) { 0, 5, 0 }) == 5, "a chunk 5 up gave [%i], not 5",
        get_camera_chunk_distance(home, (int3) { 0, 5, 0 }));
    zox_tst_check(get_camera_chunk_distance_xz(home, home) == 0, "a chunk at the camera gave [%i], not 0",
        get_camera_chunk_distance_xz(home, home));
    zox_tst_check(get_camera_chunk_distance_xz(home, (int3) { 1, 1, 1 }) == 1, "a chunk one along each axis gave [%i], not 1",
        get_camera_chunk_distance_xz(home, (int3) { 1, 1, 1 }));
    zox_tst_check(get_camera_chunk_distance_xz(home, (int3) { -2, -7, -5 }) == 5, "a chunk at (-2,-7,-5) gave [%i], not 5",
        get_camera_chunk_distance_xz(home, (int3) { -2, -7, -5 }));
    zox_tst_check(get_camera_chunk_distance_xz(home, (int3) { 0, 5, 0 }) == 0, "a chunk 5 up gave [%i], not 0: xz ignores height",
        get_camera_chunk_distance_xz(home, (int3) { 0, 5, 0 }));
    const int2 spot = { 0, 0 };
    zox_tst_check(int2_max2(spot, spot) == 0, "the same point gave [%i], not 0", int2_max2(spot, spot));
    zox_tst_check(int2_max2(spot, (int2) { 1, 1 }) == 1, "one along each axis gave [%i], not 1", int2_max2(spot, (int2) { 1, 1 }));
    zox_tst_check(int2_max2(spot, (int2) { -3, -1 }) == 3, "(-3,-1) gave [%i], not 3", int2_max2(spot, (int2) { -3, -1 }));
    zox_tst_check(get_camera_chunk2_distance(spot, spot) == 0, "the same point gave [%i], not 0", get_camera_chunk2_distance(spot, spot));
    zox_tst_check(get_camera_chunk2_distance(spot, (int2) { 1, 1 }) == 1, "one along each axis gave [%i], not 1",
        get_camera_chunk2_distance(spot, (int2) { 1, 1 }));
    zox_tst_check(get_camera_chunk2_distance(spot, (int2) { -3, -1 }) == 3, "(-3,-1) gave [%i], not 3",
        get_camera_chunk2_distance(spot, (int2) { -3, -1 }));
}

static byte zox_tst_chunk_distances_ready(ecs* world) {
    (void) world;
    return 1;
}