// tst: lod_swap, perf_fly's flight watching each chunk's lod swaps (src/terrains/voxel/tst/lod_swap.c)
byte zox_tst_lod_swap_ready(ecs* world) {
    const byte done = zox_tst_perf_fly_ready(world);
    if (zox_tst_fly_start) {
        zox_tst_ls_frame(world);
    }
    return done;
}

void zox_tst_lod_swap_check(ecs* world) {
    zox_tst_perf_fly_check(world);
    zox_log("[tst] [metric] lod_swap frames [%i] swaps [%i] holes [%i] dark [%i]",
        zox_tst_ls_frames, zox_tst_ls_swaps, zox_tst_ls_holes, zox_tst_ls_dark);
    zox_log("[tst] [metric] lod_swap holes: its mesh deleted [%i] disabled [%i] off the gpu [%i] no faces [%i], mid lod swap [%i]",
        zox_tst_ls_why[0], zox_tst_ls_why[1], zox_tst_ls_why[2], zox_tst_ls_why[3], zox_tst_ls_why_swapping);
    zox_tst_check(zox_tst_ls_swaps > 0, "no lod swaps seen, nothing tested");
    zox_tst_check(!zox_tst_ls_holes, "[%i] times a chunk drew nothing the frame after it drew (a hole)", zox_tst_ls_holes);
    zox_tst_check(!zox_tst_ls_dark, "[%i] swaps drew a mesh with its light colours unbuilt (dark)", zox_tst_ls_dark);
}
