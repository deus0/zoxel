// tst: cull_look, chunk_frustum_system on its own: which of six chunks round a camera it hides, by where the camera is and its lens
//  - a camera's CameraPlanes aren't looked at (they're written beside it): they're left empty here
// tst: cull_frame, the same through the frame: a camera turned late in it (zoxp_billboards, as portal views are placed) has
//  that frame's draws skip what it no longer sees, and take what it does
//  - turned to another side every frame, looked at from zoxp_render: a frame old by either way, it's wrong every time
//  - enough chunks that every worker has some
//  - run: bash bsh/tst.sh cull_frame (zox_cores=<n>: that many workers)
#define zox_tst_cull_sides 6
#define zox_tst_cull_chunks 192
#define zox_tst_cull_frames 24
#define zox_tst_cull_at ((float3) { -4000, 0, 4000 })     // past any other camera's view
zoxc_byte(TstCullSide);     // which side it looks to
static entity zox_tst_cull_camera, zox_tst_cull_chunk[zox_tst_cull_chunks];
static int zox_tst_cull_frame, zox_tst_cull_looks, zox_tst_cull_late;

static float3 zox_tst_cull_way(byte side) {
    float3 way = float3_zero;
    *float3_axis(&way, side / 2) = side % 2 ? -1 : 1;
    return way;
}

static float4 zox_tst_cull_turn(byte side) {
    const float3 way = zox_tst_cull_way(side);
    return quaternion_from_to((float3) { 0, 0, -1 }, way);
}

// a camera and the chunks round it, one each way, the next six further out
static void zox_tst_cull_spawn(ecs* world, byte side) {
    const entity e = zox_tst_cull_camera = zox_new();
    zox_add(e, Streamer);
    zox_add(e, Camera);
    zox_setv(e, TstCullSide, side);
    zox_setv(e, Position3D, zox_tst_cull_at);
    zox_setv(e, Rotation3D, zox_tst_cull_turn(side));
    zox_setv(e, TransformMatrix, float4x4_identity);
    zox_setv(e, ViewProjectionMatrix, float4x4_identity);
    zox_setv(e, Position3DBounds, float6_zero);
    zox_add(e, CameraPlanes);
    zox_add(e, FrustumCorners);
    float4x4 lens;
    calculate_perspective_projection_matrix(&lens, 1, camera_near_distance, 1000, 60);
    zox_setv(e, ProjectionMatrix, lens);
    for (int i = 0; i < zox_tst_cull_chunks; i++) {
        const entity chunk = zox_tst_cull_chunk[i] = zox_new();
        const float3 middle = float3_scale(zox_tst_cull_way(i % zox_tst_cull_sides), 40 + 20 * (i / zox_tst_cull_sides));
        zox_add(chunk, StreamedChunk);
        zox_setv(chunk, Position3D, float3_add(zox_tst_cull_at, float3_sub(middle, float3_single(4))));
        zox_setv(chunk, Bounds3D, float3_single(4));
        zox_setv(chunk, VoxelNode, 0);
        zox_setv(chunk, ChunkEntities, 0);
    }
}

static void zox_tst_cull_end(ecs* world) {
    for (int i = 0; i < zox_tst_cull_chunks; i++) {
        zox_delete(zox_tst_cull_chunk[i]);
    }
    zox_delete(zox_tst_cull_camera);
    zox_tst_cull_camera = 0;
}

// chunks not as a camera looking to a side has them
static int zox_tst_cull_wrong(ecs* world, byte side) {
    int wrong = 0;
    for (int i = 0; i < zox_tst_cull_chunks; i++) {
        wrong += zox_has(zox_tst_cull_chunk[i], Invisible) == (i % zox_tst_cull_sides == side);
    }
    return wrong;
}

static byte zox_tst_cull_look_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_cull_look_check(ecs* world) {
    zox_tst_cull_spawn(world, 0);
    for (byte side = 0; side < zox_tst_cull_sides; side++) {
        zox_setv(zox_tst_cull_camera, Rotation3D, zox_tst_cull_turn(side));
        zox_run(world, zox_id(chunk_frustum_system));
        const int wrong = zox_tst_cull_wrong(world, side);
        zox_tst_check(!wrong, "looking to side [%i], [%i] chunks of [%i] are hidden and seen, or not and not", side, wrong, zox_tst_cull_chunks);
    }
    // over them all, none ahead
    zox_setv(zox_tst_cull_camera, Position3D, float3_add(zox_tst_cull_at, (float3) { 0, 5000, 0 }));
    zox_run(world, zox_id(chunk_frustum_system));
    int seen = 0;
    for (int i = 0; i < zox_tst_cull_chunks; i++) {
        seen += !zox_has(zox_tst_cull_chunk[i], Invisible);
    }
    zox_tst_check(!seen, "the camera moved away, [%i] chunks are still seen", seen);
    zox_tst_cull_end(world);
}

void tst_cull_turn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(TstCullSide);
    zox_sys_out(Rotation3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TstCullSide, side);
        zox_sys_o(Rotation3D, rotation);
        rotation->value = zox_tst_cull_turn(side->value);
    }
    zox_sys_on_end();
} zoxd_system(tst_cull_turn_system);

void tst_cull_look_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TstCullSide);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TstCullSide, side);
        zox_tst_cull_looks++;
        zox_tst_cull_late += zox_tst_cull_wrong(world, side->value);
    }
    zox_sys_on_end();
} zoxd_system(tst_cull_look_system);

static byte zox_tst_cull_frame_ready(ecs* world) {
    if (!zox_tst_cull_frame++) {
        zox_tst_cull_spawn(world, 0);
        return 0;
    }
    zox_setv(zox_tst_cull_camera, TstCullSide, zox_tst_cull_frame % zox_tst_cull_sides);
    zox_tst_progress(zox_tst_cull_frame);
    return zox_tst_cull_looks >= zox_tst_cull_frames;
}

static void zox_tst_cull_frame_check(ecs* world) {
    zox_tst_check(!zox_tst_cull_late, "[%i] times of [%i] a chunk was drawn as the camera looked before", zox_tst_cull_late,
        zox_tst_cull_looks * zox_tst_cull_chunks);
    zox_tst_check(zox_tst_merged_between(world, "tst_cull_turn_system", "chunk_frustum_system"), "culled as its camera is turned");
    zox_tst_check(zox_tst_merged_between(world, "chunk_frustum_system", "tst_cull_look_system"), "drawn as it's culled");
    zox_tst_cull_end(world);
}

static void zox_tsts_cull_frame(ecs* world) {
    zoxd_byte(TstCullSide);
    zox_system(
        tst_cull_turn_system,
        zoxp_billboards,
        [in] streaming.TstCullSide,
        [out] transforms3.Rotation3D
    );
    zox_system_1(
        tst_cull_look_system,
        zoxp_render,
        [in] streaming.TstCullSide
    );
    zox_tst_add("cull_look", zox_tst_cull_look_ready, zox_tst_cull_look_check, 10);
    zox_tst_set_setup("cull_look", NULL, 1);
    zox_tst_add("cull_frame", zox_tst_cull_frame_ready, zox_tst_cull_frame_check, 10);
    zox_tst_set_setup("cull_frame", NULL, 1);
}
