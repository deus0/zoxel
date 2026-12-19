// build_views (a dev tool): a row of villagers across builds (BodyBuild, parts' fun/build.c), to look at
//  - by the player in the void, left to right: lean, muscular, average, fat, muscular and fat; shot from the front,
//    then each turned to show its side, then close up on the leanest and heaviest (tst/build_views/front.bmp, side.bmp,
//    close_lean.bmp, close_heavy.bmp)
//  - run: bash bsh/tst.sh build_views
#define zox_tst_builds_count 5
static const float2 zox_tst_builds_row[zox_tst_builds_count] = { { 0, 0 }, { 1, 0 }, { 0.5f, 0.5f }, { 0, 1 }, { 1, 1 } };
entity zox_tst_builds_npcs[zox_tst_builds_count];
int zox_tst_builds_frames = 0;

byte zox_tst_build_views_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity realm = zox_get_link(world, zox_tst_player_character(world), RealmLink);
    if (!zox_valid(zox_tst_builds_npcs[0])) {
        entity villager = 0;
        zox_each_link(world, realm, CharacterLinks, meta) {
            if (zox_has(meta, Villager) && !zox_has(meta, Guard)) {
                villager = meta;
            }
        }
        zox_tst_check(zox_valid(villager), "the realm has no villager");
        for (int i = 0; zox_valid(villager) && i < zox_tst_builds_count; i++) {
            const float3 at = float3_add(zox_tst_void_spot, (float3) { 0.6f * (i - 2), 0, 3 });
            const entity npc = spawn_character3_npc(world, villager, realm, 0, 1000, 1, 0, at, quaternion_identity,
                NULL);
            zox_setv(npc, BodyBuild, zox_tst_builds_row[i]);
            zox_add(npc, DisableMovement);
            zox_add(npc, DisableGravity);
            // no terrain to collide with or aim at (as the void player)
            zox_remove(npc, InsideBlock);
            zox_remove(npc, TerrainLink);
            zox_remove(npc, RaycastRange);
            zox_remove(npc, RaycastVoxelData);
            zox_tst_builds_npcs[i] = npc;
        }
        return !zox_valid(villager);
    }
    zox_tst_waiting = "the row's bodies built, then shot";
    for (int i = 0; i < zox_tst_builds_count; i++) {
        // combined (its chest placed: BodyDirty starts at its end, 0, before the body's spawned)
        const entity npc = zox_tst_builds_npcs[i], body = zox_get_child_by_id(world, npc, zox_id(Body));
        if (!zox_valid(body) || !zox_getv(body, PartIndex) || zox_getv(npc, BodyDirty) != zox_generate_body_end) {
            return 0;
        }
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    // settled a second, their fronts; then turned a quarter, settled, their sides; then turned back, close up on the
    //  leanest and heaviest (their clothes' fit)
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    if (zox_valid(camera)) {
        const byte close = zox_tst_builds_frames >= 140;
        const entity looked = zox_tst_builds_npcs[!close ? 2 : zox_tst_builds_frames < 170 ? 0 : 4];
        const float3 middle = float3_add(zox_getv(looked, Position3D), (float3) { 0, close ? -0.15f : 0, 0 });
        const float3 eye = float3_add(middle, (float3) { 0, 0.1f, close ? 0.9f : 2.5f });
        if (zox_get_parent(world, camera)) {
            zox_set_parent(world, camera, 0);
        }
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
    }
    const char* shot = NULL;
    if (++zox_tst_builds_frames == 60) {
        shot = "front.bmp";
    } else if (zox_tst_builds_frames == 70 || zox_tst_builds_frames == 135) {
        const float turn = zox_tst_builds_frames == 70 ? -90 * degreesToRadians : 0;
        for (int i = 0; i < zox_tst_builds_count; i++) {
            zox_setv(zox_tst_builds_npcs[i], Rotation3D, quaternion_from_euler((float3) { 0, turn, 0 }));
        }
    } else if (zox_tst_builds_frames == 130) {
        shot = "side.bmp";
    } else if (zox_tst_builds_frames == 165) {
        shot = "close_lean.bmp";
    } else if (zox_tst_builds_frames == 195) {
        shot = "close_heavy.bmp";
    }
    if (shot) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(shot));
    }
    return zox_tst_builds_frames > 200;
}

void zox_tsts_build_views(ecs* world) {
    zox_tst_add("build_views", zox_tst_build_views_ready, NULL, 120);
    zox_tst_set_args("build_views", "--window 128x128");
    zox_tst_set_setup("build_views", zox_tst_void_setup, 1);
    zox_tst_set_tool("build_views");
}
