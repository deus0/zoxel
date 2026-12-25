// tst: lod_swap, perf_fly's flight watching each chunk's lod swaps (src/terrains/voxel/tst/lod_swap.c)
//  - then it stops and watches as the land catches up, till enough swapped: flying, a slow machine loads and swaps none
#define zox_tst_lod_swap_least 10
#define zox_tst_lod_swap_seconds 60.0
byte zox_tst_lod_swap_ready(ecs* world) {
    static byte flown = 0;
    flown = flown || zox_tst_perf_fly_ready(world);
    if (zox_tst_fly_start) {
        zox_tst_ls_frame(world);
    }
    if (!flown) {
        return 0;
    }
    zox_tst_waiting = "chunks to swap lods";
    zox_tst_progress(zox_tst_ls_frames);
    return zox_tst_ls_swaps >= zox_tst_lod_swap_least || zox_current_time - zox_tst_fly_start > zox_tst_lod_swap_seconds;
}

void zox_tst_lod_swap_check(ecs* world) {
    zox_tst_perf_fly_check(world);
    zox_log("[tst] [metric] lod_swap frames [%i] swaps [%i] holes [%i] dark [%i]",
        zox_tst_ls_frames, zox_tst_ls_swaps, zox_tst_ls_holes, zox_tst_ls_dark);
    zox_log("[tst] [metric] lod_swap holes: its mesh deleted [%i] disabled [%i] off the gpu [%i] no faces [%i], mid lod swap [%i]",
        zox_tst_ls_why[0], zox_tst_ls_why[1], zox_tst_ls_why[2], zox_tst_ls_why[3], zox_tst_ls_why_swapping);
    zox_tst_check(zox_tst_ls_swaps >= zox_tst_lod_swap_least, "[%i] lod swaps seen, not [%i]", zox_tst_ls_swaps, zox_tst_lod_swap_least);
    zox_tst_check(!zox_tst_ls_holes, "[%i] times a chunk drew nothing the frame after it drew (a hole)", zox_tst_ls_holes);
    zox_tst_check(!zox_tst_ls_dark, "[%i] swaps drew a mesh with its light colours unbuilt (dark)", zox_tst_ls_dark);
}
