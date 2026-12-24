// tst: chunk_places, the position conversions in fun/positioning.c at 0, a positive and a negative position, scale 0.5
//  - block_position_to_real_position gives block * scale per axis: 3 * 0.5 = 1.5, -3 * 0.5 = -1.5, 0 * 0.5 = 0
//  - chunk_position_to_real_position1 gives block * chunk_length * scale: 3 * 4 * 0.5 = 6, -3 * 4 * 0.5 = -6
//  - get_chunk_block_position and voxel_chunk_position_xz give chunk * chunk_size: 3 * 4 = 12, -3 * 4 = -12
//  - run: bash bsh/tst.sh chunk_places
static byte zox_tst_chunk_places_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_chunk_places_check(ecs* world) {
    (void) world;
    const float scale = 0.5f;
    // block_position_to_real_position: each axis is block * scale
    const float3 r0 = block_position_to_real_position((int3) { 0, 0, 0 }, scale);
    zox_tst_check(r0.x == 0.0f && r0.y == 0.0f && r0.z == 0.0f,
        "0 blocks at scale 0.5 gave [%f %f %f], not [0 0 0]", r0.x, r0.y, r0.z);
    const float3 rp = block_position_to_real_position((int3) { 3, 3, 3 }, scale);
    zox_tst_check(rp.x == 1.5f && rp.y == 1.5f && rp.z == 1.5f,
        "3 blocks at scale 0.5 gave [%f %f %f], not [1.5 1.5 1.5]", rp.x, rp.y, rp.z);
    const float3 rn = block_position_to_real_position((int3) { -3, -3, -3 }, scale);
    zox_tst_check(rn.x == -1.5f && rn.y == -1.5f && rn.z == -1.5f,
        "-3 blocks at scale 0.5 gave [%f %f %f], not [-1.5 -1.5 -1.5]", rn.x, rn.y, rn.z);
    // chunk_position_to_real_position1: block * chunk_length * scale, chunk_length 4
    const float c0 = chunk_position_to_real_position1(0, 4, scale);
    zox_tst_check(c0 == 0.0f, "0 blocks in length 4 chunks at scale 0.5 gave [%f], not 0", c0);
    const float cp = chunk_position_to_real_position1(3, 4, scale);
    zox_tst_check(cp == 6.0f, "3 blocks in length 4 chunks at scale 0.5 gave [%f], not 6", cp);
    const float cn = chunk_position_to_real_position1(-3, 4, scale);
    zox_tst_check(cn == -6.0f, "-3 blocks in length 4 chunks at scale 0.5 gave [%f], not -6", cn);
    // get_chunk_block_position: chunk * chunk_size per axis, chunk_size 4
    const int3 g0 = get_chunk_block_position((int3) { 0, 0, 0 }, (int3) { 4, 4, 4 });
    zox_tst_check(g0.x == 0 && g0.y == 0 && g0.z == 0,
        "chunk 0 with size 4 gave [%ix%ix%i], not [0x0x0]", g0.x, g0.y, g0.z);
    const int3 gp = get_chunk_block_position((int3) { 3, 3, 3 }, (int3) { 4, 4, 4 });
    zox_tst_check(gp.x == 12 && gp.y == 12 && gp.z == 12,
        "chunk 3 with size 4 gave [%ix%ix%i], not [12x12x12]", gp.x, gp.y, gp.z);
    const int3 gn = get_chunk_block_position((int3) { -3, -3, -3 }, (int3) { 4, 4, 4 });
    zox_tst_check(gn.x == -12 && gn.y == -12 && gn.z == -12,
        "chunk -3 with size 4 gave [%ix%ix%i], not [-12x-12x-12]", gn.x, gn.y, gn.z);
    // voxel_chunk_position_xz: chunk * chunk_size per axis, chunk_size 4
    const int3 v0 = voxel_chunk_position_xz((int3) { 0, 0, 0 }, (int3) { 4, 4, 4 });
    zox_tst_check(v0.x == 0 && v0.y == 0 && v0.z == 0,
        "voxel chunk 0 with size 4 gave [%ix%ix%i], not [0x0x0]", v0.x, v0.y, v0.z);
    const int3 vp = voxel_chunk_position_xz((int3) { 3, 3, 3 }, (int3) { 4, 4, 4 });
    zox_tst_check(vp.x == 12 && vp.y == 12 && vp.z == 12,
        "voxel chunk 3 with size 4 gave [%ix%ix%i], not [12x12x12]", vp.x, vp.y, vp.z);
    const int3 vn = voxel_chunk_position_xz((int3) { -3, -3, -3 }, (int3) { 4, 4, 4 });
    zox_tst_check(vn.x == -12 && vn.y == -12 && vn.z == -12,
        "voxel chunk -3 with size 4 gave [%ix%ix%i], not [-12x-12x-12]", vn.x, vn.y, vn.z);
}