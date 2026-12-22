// tst: lighting_disabled, terrain generates and meshes with the Lighting setting off and its systems disabled
//  - a small world and one streamer, no player or game flow
//  - run: bash bsh/tst.sh lighting_disabled
static int zox_tst_disabled_stage = 0;
static int zox_tst_disabled_settled = 0;
static int zox_tst_disabled_chunks = 0;
static int zox_tst_disabled_vertices = 0;

static void zox_tst_disabled_setup() {
    zox_tst_world_setup();
    zox_lighting = 0;
    terrain_lod_far = 1;
    render_distance_y = 1;
    zox_flatlands = 1;
}

static int zox_tst_disabled_mesh_vertices(ecs* world) {
    int chunks = 0, vertices = 0;
    zox_each_begin(TerrainChunk);
        if (zox_is_prefab(e)) {
            continue;
        }
        chunks++;
        entity meshes[zox_chunk_meshes_max];
        const uint count = get_chunk_meshes(world, e, meshes);
        for (uint i = 0; i < count; i++) {
            if (zox_has(meshes[i], Disabled)) {
                continue;
            }
            if (zox_has(meshes[i], MeshRenderCount)) {
                vertices += zox_getv(meshes[i], MeshRenderCount) * 4 / 6;
            } else if (zox_has(meshes[i], MeshVertices)) {
                vertices += zox_get(meshes[i], MeshVertices)->length;
            }
        }
    zox_each_end();
    zox_tst_disabled_chunks = chunks;
    return vertices;
}

static byte zox_tst_lighting_disabled_ready(ecs* world) {
    if (zox_tst_disabled_stage == 0) {
        zox_lighting = 0;
        set_light_systems(world, 0);
        const entity terrain = zox_tst_world_ready(world);
        if (!terrain) {
            return 0;
        }
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { 0.5f, 8.0f, 0.5f });
        zox_setv(streamer, StreamerLevel, stream_level_tunk);
        zox_tst_disabled_stage = 1;
        return 0;
    }
    zox_tst_waiting = "unlit terrain meshes to settle";
    zox_tst_disabled_vertices = zox_tst_disabled_mesh_vertices(world);
    const int busy = zox_tst_terrain_busy(world, zox_tst_world_terrain);
    zox_tst_disabled_settled = zox_tst_disabled_vertices && !busy ? zox_tst_disabled_settled + 1 : 0;
    zox_tst_progress(zox_tst_disabled_chunks * 1000 + zox_tst_disabled_vertices);
    return zox_tst_disabled_settled >= 4;
}

static void zox_tst_lighting_disabled_check(ecs* world) {
    zox_log("[tst] lighting_disabled: [%i] chunks, [%i] shown mesh vertices", zox_tst_disabled_chunks,
        zox_tst_disabled_vertices);
    zox_tst_check(!zox_lighting, "the lighting setting turned itself back on");
    zox_tst_check(zox_tst_disabled_chunks > 0, "no terrain chunks spawned with lighting off");
    zox_tst_check(zox_tst_disabled_vertices > 0, "no terrain mesh drew with lighting off");
    zox_lighting = 1;
    set_light_systems(world, 1);
}
