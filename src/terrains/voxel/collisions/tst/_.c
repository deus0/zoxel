// terrain collision tests (terrain_collision_system), each on a tiny terrain of its own, gravity any way (frame.c)
//  - terrain_collisions: landing, fast falls, walls, seams, edges, steps, holes (collisions.c)
//  - terrain_low_lod: falling and fast wall collisions against a chunk coarser than its terrain (low_lod.c)
//  - terrain_tipping: turned bodies tip, settle on a face, a Balanced one stands (tipping.c)
//  - terrain_ledges: a body as big as a character gets into gaps 2 blocks tall, up a step and off their middle (ledges.c)
//  - terrain_stairs: a body as big as a character walks up stairs (zox_block_stairs), not up a solid step (stairs.c)
//  - terrain_hole: a body in a hole a block wide, a part sticking out of its box, walks to its side and jumps out (hole.c)
//  - terrain_friction: a body slides further on slippery blocks (BlockFriction) than normal ones (friction.c)
//  - grass_burst: a burst on a vox with a palette takes its colours, not the fallback (grass_burst.c)
//  - terrain_recording: a fixed script of bodies, each step written down, to compare bit for bit (recording.c)
//  - performance: perf_voxel_queries, perf_voxel_bodies, perf_voxel_doors (perf_queries.c, perf_bodies.c)
//  - run: bash bsh/tst.sh terrain_collisions (or _10fps, _30fps, _up, _x, _z), terrain_low_lod,
//      terrain_ledges (or _10fps, _30fps, _x), terrain_stairs (or _10fps, _30fps, _x), terrain_hole, terrain_friction,
//      grass_burst
#include "frame.c"
#include "collisions.c"
#include "low_lod.c"
#include "ledges.c"
#include "stairs.c"
#include "tipping.c"
#include "hole.c"
#include "friction.c"
#include "grass_burst.c"
#include "recording.c"
#include "perf_queries.c"
#include "perf_bodies.c"

void zox_tsts_terrain_collisions() {
    zox_tsts_terrain_low_lod();
    zox_tst_add("grass_burst", zox_tst_grass_burst_ready, zox_tst_grass_burst_check, 5);
    zox_tst_add_physics("terrain_collisions", zox_tst_terrain_collisions_ready, zox_tst_terrain_collisions_check, 40);
    zox_tst_add("terrain_collisions_up", zox_tst_terrain_collisions_ready, zox_tst_terrain_collisions_check, 40);
    zox_tst_set_setup("terrain_collisions_up", zox_tst_tc_frame_up_setup, 0);
    zox_tst_add("terrain_collisions_x", zox_tst_terrain_collisions_ready, zox_tst_terrain_collisions_check, 40);
    zox_tst_set_setup("terrain_collisions_x", zox_tst_tc_frame_x_setup, 0);
    zox_tst_add("terrain_collisions_z", zox_tst_terrain_collisions_ready, zox_tst_terrain_collisions_check, 40);
    zox_tst_set_setup("terrain_collisions_z", zox_tst_tc_frame_z_setup, 0);
    zox_tst_add_physics("terrain_ledges", zox_tst_terrain_ledges_ready, zox_tst_terrain_ledges_check, 40);
    zox_tst_add_physics("terrain_tipping", zox_tst_terrain_tipping_ready, zox_tst_terrain_tipping_check, 40);
    zox_tst_add("terrain_ledges_x", zox_tst_terrain_ledges_ready, zox_tst_terrain_ledges_check, 40);
    zox_tst_set_setup("terrain_ledges_x", zox_tst_tc_frame_x_setup, 0);
    zox_tst_add_physics("terrain_stairs", zox_tst_terrain_stairs_ready, zox_tst_terrain_stairs_check, 40);
    zox_tst_add("terrain_stairs_x", zox_tst_terrain_stairs_ready, zox_tst_terrain_stairs_check, 40);
    zox_tst_set_setup("terrain_stairs_x", zox_tst_tc_frame_x_setup, 0);
    zox_tst_add("terrain_hole", zox_tst_terrain_hole_ready, zox_tst_terrain_hole_check, 40);
    zox_tst_add_physics("terrain_friction", zox_tst_terrain_friction_ready, zox_tst_terrain_friction_check, 40);
    zox_tst_add("terrain_recording", zox_tst_tr_ready, zox_tst_tr_check, 60);
    zox_tst_set_setup("terrain_recording", NULL, 1);
    zox_tsts_perf_voxel();
}
