// tst: streamer_margin, a half block margin keeps a streamer from re streaming across a chunk edge
//  - crossing an edge by a quarter of a block and back keeps the stream position
//  - crossing by three quarters takes the new chunk, a quarter back keeps the new one
//  - the same over the edge at 0 into the negative chunks
//  - a jump of several chunks is taken at once
//  - run: bash bsh/tst.sh streamer_margin

static void zox_tst_streamer_margin_at(ecs* world, entity mover, float3 position) {
    zox_setv(mover, Position3D, position);
    zox_run(world, zox_id(stream_position_system));
}

static byte zox_tst_streamer_margin_ready(ecs* world) {
    // tscale 1, chunk length 2 (depth 1): the edge at 0 sits between chunk -1 and chunk 0
    const float3 zero = { 0, 0, 0 };
    const int3 zeroi = { 0, 0, 0 };
    const int2 zero2 = { 0, 0 };
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, 1.0f);
    zox_setv(terrain, NodeDepth, 1);
    const entity mover = zox_new();
    zox_setv(mover, Position3D, zero);
    zox_setv(mover, StreamPosition, zeroi);
    zox_setv(mover, StreamPosition2, zero2);
    zox_add(mover, Streamer);
    zox_link(world, mover, StreamLink, terrain);
    // over the edge at 0 from the positive side
    zox_tst_streamer_margin_at(world, mover, (float3) { -0.25f, 0, 0 });
    const int3 p = zox_getv(mover, StreamPosition);
    zox_tst_check(p.x == 0, "a quarter crossing of the edge moved the stream position [%i]", p.x);
    zox_tst_streamer_margin_at(world, mover, (float3) { 0.25f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == 0, "a quarter crossing back moved the stream position [%i]", zox_getv(mover, StreamPosition).x);
    zox_tst_streamer_margin_at(world, mover, (float3) { -0.75f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == -1, "a three quarter crossing did not take the new chunk [%i]", zox_getv(mover, StreamPosition).x);
    zox_tst_streamer_margin_at(world, mover, (float3) { -0.5f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == -1, "a quarter back lost the new chunk [%i]", zox_getv(mover, StreamPosition).x);
    // the same over the edge at 0 from the negative side
    zox_tst_streamer_margin_at(world, mover, (float3) { 0.25f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == -1, "a quarter crossing into the positive chunks moved the stream position [%i]", zox_getv(mover, StreamPosition).x);
    zox_tst_streamer_margin_at(world, mover, (float3) { 0.75f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == 0, "a three quarter crossing did not take the positive chunk [%i]", zox_getv(mover, StreamPosition).x);
    zox_tst_streamer_margin_at(world, mover, (float3) { 0.5f, 0, 0 });
    zox_tst_check(zox_getv(mover, StreamPosition).x == 0, "a quarter back lost the positive chunk [%i]", zox_getv(mover, StreamPosition).x);
    // a jump of several chunks is taken at once
    zox_tst_streamer_margin_at(world, mover, (float3) { 10, 0, 0 });
    const int3 jumped = zox_getv(mover, StreamPosition);
    zox_tst_check(jumped.x == 5 && jumped.y == 0 && jumped.z == 0, "a jump of several chunks was not taken at once [%i %i %i]", jumped.x, jumped.y, jumped.z);
    const int2 jumped2 = zox_getv(mover, StreamPosition2);
    zox_tst_check(jumped2.x == 5 && jumped2.y == 0, "the jump did not follow into the column [%i %i]", jumped2.x, jumped2.y);
    zox_delete(mover);
    zox_delete(terrain);
    return 1;
}

static void zox_tst_streamer_margin_check(ecs* world) {
    (void) world;
}

void zox_tsts_streamer_margin(ecs* world) {
    (void) world;
    zox_tst_add("streamer_margin", zox_tst_streamer_margin_ready, zox_tst_streamer_margin_check, 30);
}