// tool: chest_view (bsh/tools/view_chest.sh), a chest opened on the lit test level for screenshots.
//  The behavior checks are chest_open and chest_lid.
//  - a chest placed near the player (as tst chest_open), the player stood 3.5 blocks in front (in reach) of it facing it
//  - captures chest_shut.png once its terrain settles; its lid alone swung (no windows: on a small screen they hide
//    it), chest_swing.png half way, chest_lid.png open; then opened by its player, chest_open.png, its "Chest"
//    window and the inventory's
static byte zox_tst_cview_stage = 0;
static int3 zox_tst_cview_base;
static double zox_tst_cview_time = 0;

byte zox_tst_chest_view_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_cview_stage == 0) {
        zox_tst_waiting = "air for a chest";
        if (zox_tst_chest_place(world, character, &zox_tst_cview_base)) {
            zox_tst_cview_stage = 1;
            zox_tst_cview_time = zox_current_time;
        }
        return zox_current_time > 120;
    }
    const entity vox = terrain_vode_at(world, terrain, zox_tst_cview_base);
    if (zox_tst_cview_stage == 1) {
        zox_tst_waiting = "the chest placed, the terrain settled";
        zox_tst_chest_stand(world, character, zox_tst_cview_base, 3.5f);
        if (!zox_valid(vox) || zox_tst_terrain_busy(world, terrain) || zox_current_time - zox_tst_cview_time < 2) {
            return zox_current_time - zox_tst_cview_time > 60;
        }
        const float3 p = zox_getv(character, Position3D), c = zox_getv(vox, Position3D);
        const float3 forward = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, -1 });
        const entity camera = zox_get_link(world, zox_get_link(world, character, PlayerLink), CameraLink);
        const float3 cf = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
        zox_log("[tst] chest_view: chest [%i %i %i] at [%.2f %.2f %.2f], player at [%.2f %.2f %.2f] forward [%.2f %.2f %.2f] camera at [%.2f %.2f %.2f] forward [%.2f %.2f %.2f]",
            zox_tst_cview_base.x, zox_tst_cview_base.y, zox_tst_cview_base.z, c.x, c.y, c.z, p.x, p.y, p.z, forward.x, forward.y, forward.z,
            zox_getv(camera, Position3D).x, zox_getv(camera, Position3D).y, zox_getv(camera, Position3D).z, cf.x, cf.y, cf.z);
        zox_tst_ui_capture("chest_shut.png");
        zox_tst_cview_stage = 2;
        return 0;
    }
    if (zox_tst_cview_stage == 2) {
        zox_setv(vox, ChestOpen, 1);    // its lid alone first: on a small screen its windows hide it
        zox_tst_cview_stage = 3;
        return 0;
    }
    if (zox_tst_cview_stage == 3) {
        zox_tst_waiting = "the lid half way open";
        if (zox_getv(vox, ChestSwing) < 0.5f) {
            return 0;
        }
        zox_tst_ui_capture("chest_swing.png");
        zox_tst_cview_stage = 4;
        return 0;
    }
    if (zox_tst_cview_stage == 4) {
        zox_tst_waiting = "the lid open";
        if (zox_getv(vox, ChestSwing) < 1) {
            return 0;
        }
        zox_tst_ui_capture("chest_lid.png");
        zox_setv(vox, ChestOpen, 0);
        zox_tst_cview_stage = 5;
        return 0;
    }
    if (zox_tst_cview_stage == 5) {
        zox_tst_waiting = "the lid shut again";
        if (zox_getv(vox, ChestSwing) > 0) {
            return 0;
        }
        chest_use(world, character, zox_tst_cview_base);    // opened by its player: its windows
        zox_tst_cview_stage = 6;
        zox_tst_cview_time = zox_current_time;
        return 0;
    }
    if (zox_tst_cview_stage == 6) {
        zox_tst_waiting = "the chest open, its windows up";
        if (zox_getv(vox, ChestSwing) < 1 || zox_current_time - zox_tst_cview_time < 1) {
            return 0;
        }
        zox_tst_ui_capture("chest_open.png");
        zox_tst_cview_stage = 7;
        return 0;
    }
    return 1;
}

void zox_tst_chest_view_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_cview_stage == 7, "chest_view stopped at stage [%i]", zox_tst_cview_stage);
    const char* captures[] = { "chest_shut.png", "chest_swing.png", "chest_lid.png", "chest_open.png" };
    for (byte i = 0; i < sizeof(captures) / sizeof(captures[0]); i++) {
        zox_tst_check(file_exists(zox_tst_path(captures[i])), "chest_view did not write [%s]", captures[i]);
    }
}
