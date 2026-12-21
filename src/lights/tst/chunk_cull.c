// tst: chunk_cull, a chunk's cull reaches its meshes (Invisible) and the draws skip them
//  - a camera (a Streamer, its planes as the camera systems make them) and two bare streamed chunks, one ahead and
//    one behind, a mesh each, far from the origin: no terrain, game or player
//  - chunk_frustum_system hides the one behind: its mesh tagged, not in its draw's query; the one ahead's drawn
//  - a revision spawned under the hidden chunk is hidden at once (chunk_mesh_spawn_revision), and a reused one that
//    kept an old visibility takes its chunk's when shown (chunk_mesh_show)
//  - the camera turned round: the cull flips, both ways
//  - run: bash bsh/tst.sh chunk_cull
typedef struct {
    entity camera;
    entity tilemap;
    entity chunks[2];       // 0 ahead, 1 behind
    entity materials[2];
    entity meshes[2];
    entity spawned;         // spawned under the hidden chunk
    entity reused;          // its tag taken off, then shown again under the hidden chunk
    byte stage;
    int frames;
    byte culled_first;      // the one behind culled, its mesh tagged, the one ahead not
    byte skipped_first;     // the draw skipped the hidden mesh and took the shown one
    byte spawned_hidden;
    byte reused_hidden;
    byte flipped;           // turned round: the one ahead hidden, the one behind shown
    byte skipped_flipped;
} zox_tst_chunk_cull_state;
zox_tst_chunk_cull_state zox_tst_chunk_cull;
// far from the origin, past any other camera's view (the menu's, in the full app); its camera sees 100 ahead
#define zox_tst_chunk_cull_at ((float3) { 4000, 0, 4000 })

// the camera's planes and bounds, looking down -z or turned round to +z
static inline void zox_tst_chunk_cull_look(ecs* world, entity camera, byte turned) {
    const float4 rotation = turned ? quaternion_from_euler((float3) { 0, M_PI, 0 }) : quaternion_identity;
    const zox_tst_frustum f = zox_tst_frustum_make(zox_tst_chunk_cull_at, rotation, 16 / 9.0f, 60, 100);
    CameraPlanes* planes = zox_getm(camera, CameraPlanes);
    for (int i = 0; i < zox_camera_planes; i++) {
        planes->value[i] = f.planes[i];
    }
    zox_setv(camera, Position3DBounds, f.bounds);
}

// its draw: the gpu's or the cpu's
static inline entity zox_tst_chunk_cull_draw(ecs* world, entity mesh) {
    return zox_has(mesh, GpuMesh) ? zox_id(chunk_gpu_render_system) : zox_id(chunk3_textured_render_system);
}

static inline byte zox_tst_chunk_cull_drawn(ecs* world, entity mesh) {
    return zox_system_matches(world, zox_tst_chunk_cull_draw(world, mesh), mesh);
}

static inline entity zox_tst_chunk_cull_mesh(ecs* world, byte i, byte depth) {
    const entity mesh = spawn_chunk_mesh_textured(world, zox_tst_chunk_cull.materials[i], float4x4_identity, depth,
        zox_has(zox_tst_chunk_cull.chunks[i], Invisible), zox_tst_chunk_cull.tilemap, zox_block_material_solid);
    zox_remove(mesh, BuildMesh);    // never meshed: what's checked is its tags
    return mesh;
}

static inline void zox_tst_chunk_cull_spawn(ecs* world) {
    zox_tst_chunk_cull_state* s = &zox_tst_chunk_cull;
    s->camera = zox_new();
    zox_add(s->camera, Streamer);
    zox_add(s->camera, CameraPlanes);
    zox_tst_chunk_cull_look(world, s->camera, 0);
    s->tilemap = zox_new();
    for (byte i = 0; i < 2; i++) {
        const entity chunk = zox_new();
        zox_add(chunk, StreamedChunk);
        zox_setv(chunk, Position3D, float3_add(zox_tst_chunk_cull_at, (float3) { -4, -4, i ? 40 : -48 }));
        zox_setv(chunk, Bounds3D, float3_single(4));
        zox_setv(chunk, VoxelNode, 0);
        zox_setv(chunk, ChunkEntities, 0);
        zox_setv(chunk, ChunkNeighbors, { 0 });    // shown, its neighbours' lights are read (none)
        zox_setv(chunk, TransformMatrix, float4x4_identity);   // a revision with no active mesh takes it
        s->chunks[i] = chunk;
        s->materials[i] = spawn_chunk_material(world, chunk, zox_block_material_solid, s->tilemap);
        s->meshes[i] = zox_tst_chunk_cull_mesh(world, i, 4);
        zox_remove(s->meshes[i], Disabled);     // shown, as a lod swap leaves it
    }
}

byte zox_tst_chunk_cull_ready(ecs* world) {
    zox_tst_chunk_cull_state* s = &zox_tst_chunk_cull;
    s->frames++;
    if (s->stage == 0) {
        zox_tst_chunk_cull_spawn(world);
        s->stage = 1;
        return 0;
    }
    if (s->stage == 1) {
        zox_tst_waiting = "the chunk behind the camera culled";
        if (!zox_has(s->chunks[1], Invisible) || !zox_has(s->meshes[1], Invisible)) {
            return 0;
        }
        s->culled_first = !zox_has(s->chunks[0], Invisible) && !zox_has(s->meshes[0], Invisible);
        s->skipped_first = zox_tst_chunk_cull_drawn(world, s->meshes[0]) && !zox_tst_chunk_cull_drawn(world, s->meshes[1]);
        // the frustum only passes a change: both of these are left to their setters
        s->spawned = chunk_mesh_spawn_revision(world, s->chunks[1], s->materials[1], 3);
        zox_remove(s->spawned, BuildMesh);
        s->reused = zox_tst_chunk_cull_mesh(world, 1, 2);
        zox_remove(s->reused, Invisible);  // what it kept from when its chunk was seen
        s->stage = 2;
        return 0;
    }
    if (s->stage == 2) {
        zox_tst_waiting = "the new meshes made";
        if (!zox_valid(s->spawned) || zox_get_parent(world, s->spawned) != s->materials[1]) {
            return 0;
        }
        s->spawned_hidden = zox_has(s->spawned, Invisible) && !zox_tst_chunk_cull_drawn(world, s->spawned);
        if (zox_has(s->reused, Invisible)) {
            return 0;   // its removal merges with the spawn's add
        }
        chunk_mesh_show(world, s->materials[1], s->reused);
        s->stage = 3;
        return 0;
    }
    if (s->stage == 3) {
        zox_tst_waiting = "the reused mesh shown";
        if (zox_has(s->reused, Disabled)) {
            return 0;
        }
        s->reused_hidden = zox_has(s->reused, Invisible) && !zox_tst_chunk_cull_drawn(world, s->reused);
        zox_tst_chunk_cull_look(world, s->camera, 1);
        s->stage = 4;
        return 0;
    }
    zox_tst_waiting = "the camera turned round: the cull flipped";
    if (!zox_has(s->chunks[0], Invisible) || !zox_has(s->meshes[0], Invisible) || zox_has(s->meshes[1], Invisible)) {
        return 0;
    }
    s->flipped = !zox_has(s->chunks[1], Invisible) && !zox_has(s->reused, Invisible);
    s->skipped_flipped = !zox_tst_chunk_cull_drawn(world, s->meshes[0]) && zox_tst_chunk_cull_drawn(world, s->reused);
    return 1;
}

void zox_tst_chunk_cull_check(ecs* world) {
    const zox_tst_chunk_cull_state* s = &zox_tst_chunk_cull;
    zox_tst_check(s->culled_first, "the chunk ahead or its mesh was hidden with the one behind");
    zox_tst_check(s->skipped_first, "the draw took the hidden mesh, or skipped the shown one");
    zox_tst_check(s->spawned_hidden, "a mesh spawned under a hidden chunk wasn't hidden at once");
    zox_tst_check(s->reused_hidden, "a reused mesh shown under a hidden chunk kept its old visibility");
    zox_tst_check(s->flipped, "turned round, the chunk behind or its meshes stayed hidden");
    zox_tst_check(s->skipped_flipped, "turned round, the draws didn't follow the cull");
    zox_delete(s->camera);
    zox_delete(s->chunks[0]);
    zox_delete(s->chunks[1]);
    zox_delete(s->tilemap);
}

void zox_tsts_chunk_cull() {
    zox_tst_add("chunk_cull", zox_tst_chunk_cull_ready, zox_tst_chunk_cull_check, 10);
    zox_tst_set_setup("chunk_cull", NULL, 1);
}
