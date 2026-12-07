// tst: stream_end_gate, the player-facing loading gate waits for every near chunk, not a percentage of them
static byte zox_tst_stream_gate_old_near;
static byte zox_tst_stream_gate_old_y;

static entity zox_tst_stream_gate_chunk(ecs* world, entity terrain) {
    const entity chunk = zox_new();
    zox_add(chunk, Chunk3);
    zox_setv(chunk, RenderDistance, 0);
    zox_set_parent_non_fragment(world, chunk, terrain);
    return chunk;
}

static byte zox_tst_stream_end_gate_ready(ecs* world) {
    static int stage;
    static entity terrain;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_stream_gate_old_near = terrain_lod_near;
        zox_tst_stream_gate_old_y = render_distance_y;
        terrain_lod_near = 2;
        render_distance_y = 0;
        terrain = zox_new();
        zox_add(terrain, Loading);
        zox_setv(terrain, StreamEndEvent, NULL);
        zox_setv(terrain, TerrainSpawnQueue, 0);
        ChunkLinks links = { .value = create_int3_hashmap(1) };
        zox_set_ptr(terrain, ChunkLinks, links);
        for (int i = 0; i < 23; i++) {
            zox_tst_stream_gate_chunk(world, terrain);
        }
        stage++;
        return 0;
    }
    zox_run(world, zox_id(stream_end_system));
    if (stage == 1) {
        zox_tst_check(zox_has(terrain, Loading), "the loading gate ended with only 23 of 25 near chunks visible");
        zox_tst_stream_gate_chunk(world, terrain);
        zox_tst_stream_gate_chunk(world, terrain);
        stage++;
        return 0;
    }
    zox_tst_check(!zox_has(terrain, Loading), "the loading gate did not end with all 25 near chunks visible");
    zox_delete(terrain);
    terrain_lod_near = zox_tst_stream_gate_old_near;
    render_distance_y = zox_tst_stream_gate_old_y;
    return 1;
}

static void zox_tst_stream_end_gate_check(ecs* world) {
    (void) world;
}

void zox_tsts_stream_end(ecs* world) {
    (void) world;
    zox_tst_add("stream_end_gate", zox_tst_stream_end_gate_ready, zox_tst_stream_end_gate_check, 30);
    zox_tst_set_setup("stream_end_gate", NULL, 1);
}
