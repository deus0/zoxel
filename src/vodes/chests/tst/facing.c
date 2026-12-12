// tst: chest_facing, a chest placed faces its placer (BlockFacing, chunks3 block_place_data), pure
//  - looked at along each of 4 ways and 4 slanted ones (down and across): its block data a turn, its front (+z turned)
//    back along the look's main way, to its placer
//  - the antithesis: a block without BlockFacing keeps no turn (data 0)
//  - run: bash bsh/tst.sh chest_facing
static byte zox_tst_chest_facing_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_chest_facing_check(ecs* world) {
    const entity facing = zox_new();
    zox_add(facing, BlockFacing);
    const entity plain = zox_new();
    const float3 looks[8] = { { 0, 0, 1 }, { 1, 0, 0 }, { 0, 0, -1 }, { -1, 0, 0 },
        { 0.3f, -0.5f, 0.8f }, { 0.9f, -0.4f, -0.2f }, { -0.2f, -0.7f, -0.6f }, { -0.8f, 0.2f, 0.3f } };
    int wrong = 0, kept = 0;
    for (byte i = 0; i < 8; i++) {
        const byte data = block_place_data(world, facing, looks[i]);
        const int3 front = block_direction_offset(block_data_direction(data), (int3) { 0, 0, 1 });
        // its look's main way along the ground
        const int3 main = fabsf(looks[i].x) > fabsf(looks[i].z) ? (int3) { looks[i].x > 0 ? 1 : -1, 0, 0 } :
            (int3) { 0, 0, looks[i].z > 0 ? 1 : -1 };
        wrong += !data || !int3_equals(front, int3_scale(main, -1));
        kept += block_place_data(world, plain, looks[i]) != 0;
    }
    zox_tst_check(!wrong, "[%i] of 8 chests didn't face their placer", wrong);
    zox_tst_check(!kept, "[%i] plain blocks were given a turn", kept);
    zox_delete(facing);
    zox_delete(plain);
}
