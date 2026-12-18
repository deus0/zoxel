// A dropped voxel item uses the same cloned mesh path as an item in the player's hand.
static byte zox_tst_dropped_vox_item_ready(ecs* world) {
    static entity pickup;
    static byte captured;
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (!pickup) {
        const entity character = zox_tst_player_character(world);
        const entity realm = zox_get_link(world, character, RealmLink);
        const entity cookie = zox_tst_held_cookie(world, realm);
        const entity camera = zox_get_link(world, dbg_player, CameraLink);
        if (!zox_valid(cookie) || !zox_valid(camera)) {
            return 0;
        }
        const float3 position = float3_add(zox_getv(camera, Position3D),
            float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1.5f }));
        pickup = spawn_item_world_from_meta(world, realm, 0, cookie, position, 0.3f);   // no terrain: held in view
        return 0;
    }
    if (!captured) {
        zox_tst_waiting = "the dropped item's cloned mesh upload";
        const entity mesh = zox_get_child_by_id(world, pickup, zox_id(Mesh));
        if (!zox_valid(mesh) || zox_has(mesh, MeshDirty)) {
            return 0;
        }
        const MeshVertices* vertices = zox_get(mesh, MeshVertices);
        const MeshIndicies* indices = zox_get(mesh, MeshIndicies);
        // filled once its model's meshed (a clone of a model still meshing waits empty), a few seconds at most
        static int waited = 0;
        if (!(vertices && vertices->length) && ++waited < 300) {
            return 0;
        }
        zox_log("[tst] [metric] dropped_vox_item its mesh filled after [%i] frames", waited);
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
        zox_tst_ui_capture("dropped_vox_item.bmp");
        captured = 1;
        return 0;
    }
    return !zox_screenshot_request[0];
}

static void zox_tst_dropped_vox_item_check(ecs* world) {
    zox_tst_ui_fixture_check(world);
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("dropped_vox_item.bmp"), &size);
    int colored = 0;
    if (pixels) {
        for (int y = size.y * 2 / 5; y < size.y * 3 / 5; y++) {
            for (int x = size.x * 2 / 5; x < size.x * 3 / 5; x++) {
                const byte* p = &pixels[((size_t) y * size.x + x) * 3];
                colored += int_max(p[0], int_max(p[1], p[2])) - int_min(p[0], int_min(p[1], p[2])) > 20;
            }
        }
    }
    free(pixels);
    zox_tst_check(colored > 100, "the dropped voxel item did not draw in front of the camera");
}
