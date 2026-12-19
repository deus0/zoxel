// tst: dropped_vox_item, a dropped vox item's mesh is its model's cloned (MeshCloneLink), the same path as an item in a
//  hand, and it draws
//  - world_only.c's realm, a vox item of its own (a red noisy model, as item_sizes'), dropped with no terrain (held
//    where it's put, spawn_item_world_from_meta) 1.5 in front of a camera of its own, no game or player
//  - its mesh filled once its model's meshed (a clone of a model still meshing waits empty), its vertices in the unit
//    box, its indices in range; then its red seen in the middle of tst/dropped_vox_item.bmp
//  - run: bash bsh/tst.sh dropped_vox_item
static const float3 zox_tst_dvi_at = { 0, 100, 0 };
static entity zox_tst_dvi_pickup, zox_tst_dvi_camera;
static byte zox_tst_dvi_stage;
static int zox_tst_dvi_frames;
static uint zox_tst_dvi_passes;

static void zox_tst_dvi_spawn(ecs* world) {
    const entity realm = zox_tst_world_realm;
    const entity model = spawn_model_lods_generated(world, realm, "fixture red", block_graph_noisey, color_red, block_depth, 666);
    const entity meta = zox_ins(world, prefab_item);
    zox_add(meta, ItemVox);
    zox_link(world, meta, ModelLink, model);
    zox_set_parent(world, meta, realm);
    zox_tst_dvi_pickup = spawn_item_world_from_meta(world, realm, 0, meta, zox_tst_dvi_at, 0.3f);
    nohud = 1;      // a full app's boot menu over the middle isn't the item
    const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
    if (zox_valid(game_view)) {
        zox_setv(game_view, Invisible, 1);
    }
    zox_tst_dvi_camera = spawn_viewport_camera(world, main_app, float3_add(zox_tst_dvi_at, (float3) { 0, 0, 1.5f }),
        quaternion_identity, 60, viewport_grid_cell(0, 1, 1));
}

static byte zox_tst_dropped_vox_item_ready(ecs* world) {
    zox_tst_progress(zox_tst_dvi_stage);
    if (zox_tst_dvi_stage == 0) {
        zox_tst_waiting = "rendering and the test realm";
        if (!zox_tst_world_ready(world) || !rendering || !zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
            return 0;
        }
        zox_tst_dvi_spawn(world);
        zox_tst_dvi_stage = 1;
        return 0;
    }
    if (zox_tst_dvi_stage == 1) {
        zox_tst_waiting = "the dropped item's cloned mesh upload";
        const entity mesh = zox_get_child_by_id(world, zox_tst_dvi_pickup, zox_id(Mesh));
        if (!zox_valid(mesh) || zox_has(mesh, MeshDirty)) {
            return 0;
        }
        const MeshVertices* vertices = zox_get(mesh, MeshVertices);
        const MeshIndicies* indices = zox_get(mesh, MeshIndicies);
        // filled once its model's meshed, a few seconds at most
        if (!(vertices && vertices->length) && ++zox_tst_dvi_frames < 300) {
            return 0;
        }
        zox_log("[tst] [metric] dropped_vox_item its mesh filled after [%i] frames", zox_tst_dvi_frames);
        zox_tst_check(zox_get_link(world, mesh, MeshCloneLink) && vertices && vertices->length && indices && indices->length,
            "the dropped item did not get its voxel mesh");
        if (vertices && indices) {
            byte valid = 1;
            for (int i = 0; i < vertices->length; i++) {
                const float3 v = vertices->value[i];
                valid &= fabsf(v.x) <= 1 && fabsf(v.y) <= 1 && fabsf(v.z) <= 1;
            }
            for (int i = 0; i < indices->length; i++) {
                valid &= indices->value[i] >= 0 && indices->value[i] < vertices->length;
            }
            zox_tst_check(valid, "the dropped item's cloned GPU mesh contains invalid vertices or indices");
        }
        zox_tst_dvi_passes = zox_tst_camera_render_passes;
        zox_tst_dvi_stage = 2;
        return 0;
    }
    if (zox_tst_dvi_stage == 2) {
        zox_tst_waiting = "its camera drawing";
        if (zox_has(zox_tst_dvi_camera, Initialize) || zox_has(zox_tst_dvi_camera, PreInitialize) ||
            zox_tst_camera_render_passes < zox_tst_dvi_passes + 3)
        {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("dropped_vox_item.bmp"));
        zox_tst_dvi_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the screenshot";
    return !zox_screenshot_request[0];
}

static void zox_tst_dropped_vox_item_check(ecs* world) {
    (void) world;
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("dropped_vox_item.bmp"), &size);
    zox_tst_check(pixels, "no dropped_vox_item.bmp screenshot");
    int red = 0;
    if (pixels) {
        for (int y = size.y * 2 / 5; y < size.y * 3 / 5; y++) {
            for (int x = size.x * 2 / 5; x < size.x * 3 / 5; x++) {
                const byte* p = &pixels[((size_t) y * size.x + x) * 3];
                red += p[0] > p[1] + 40 && p[0] > p[2] + 40;
            }
        }
    }
    free(pixels);
    zox_log("[tst] [metric] dropped_vox_item [%i] red pixels in the middle", red);
    zox_tst_check(red > 100, "the dropped voxel item did not draw in front of the camera, [%i] red pixels", red);
}

void zox_tsts_dropped_vox_item(ecs* world) {
    (void) world;
    zox_tst_add("dropped_vox_item", zox_tst_dropped_vox_item_ready, zox_tst_dropped_vox_item_check, 30);
    zox_tst_set_args("dropped_vox_item", "--window 256x256");
    zox_tst_set_setup("dropped_vox_item", zox_tst_renderer_setup_or(NULL), 1);
    zox_tst_set_app("dropped_vox_item");
}
