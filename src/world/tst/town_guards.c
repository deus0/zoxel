// tst: town_guards, a town has guards: villagers in the realm's plate set, a sword on the back (sys/equipment.c)
//  - the town of town_villagers (npcs/tst/town_villagers.c): its chunks spawn their npcs, a guard among them, its body
//    built, every gear slot filled (its plate) and its sword on its back, its build muscular
//  - guard_view (a dev tool): a guard spawned by the player in the void, shot from the front and the back
//    (tst/guard_view/front.bmp, back.bmp), to look at
//  - run: bash bsh/tst.sh town_guards
entity zox_tst_guards_npc = 0;
int zox_tst_guards_frames = 0;

// its body built, its sword on its back
static byte zox_tst_guards_dressed(ecs* world, entity npc) {
    const entity body = zox_valid(npc) ? zox_get_child_by_id(world, npc, zox_id(Body)) : 0;
    const entity back = zox_valid(body) ? get_equip_slot_in_children(world, body, zox_id(HeldSlot)) : 0;
    if (!back || zox_getv(npc, BodyDirty) != zox_generate_body_end) {
        return 0;
    }
    const entity worn = zox_get_link(world, back, DataLink);
    return zox_valid(worn) && zox_has(worn, Sword);
}

byte zox_tst_town_guards_ready(ecs* world) {
    if (!zox_valid(zox_tst_guards_npc)) {
        if (!zox_tst_town_villagers_ready(world)) {
            return 0;
        }
        for (int i = 0; i < zox_tst_tv_chunks && !zox_tst_guards_npc; i++) {
            zox_each_link(world, zox_tst_tv_chunk[i], ChunkCharacters, npc) {
                if (zox_valid(npc) && zox_has(npc, Guard)) {
                    zox_tst_guards_npc = npc;
                }
            }
        }
        if (!zox_valid(zox_tst_guards_npc)) {
            return 1;   // the check says so
        }
    }
    zox_tst_waiting = "the town's guard in its plate, its sword on its back";
    return zox_tst_guards_dressed(world, zox_tst_guards_npc) || ++zox_tst_guards_frames > 1200;
}

void zox_tst_town_guards_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_guards_npc), "the town spawned no guard");
    if (!zox_valid(zox_tst_guards_npc)) {
        return;
    }
    zox_tst_check(zox_has(zox_tst_guards_npc, Villager), "the guard isn't a villager");
    // muscular, not heavy (its kind's BodyBuildRange, the game's data)
    const float3 build = zox_has(zox_tst_guards_npc, BodyBuild) ? zox_getv(zox_tst_guards_npc, BodyBuild) : float3_zero;
    zox_tst_check(build.x >= 0.6f && build.y <= 0.5f, "the guard's build is [%.2f %.2f], not muscular", build.x, build.y);
    zox_tst_check(zox_tst_guards_dressed(world, zox_tst_guards_npc), "the guard's sword isn't on its back");
    // every gear slot holds a piece, the plate (its helm, cuirass, gauntlets and the rest), but its backpack's and one hand's
    const entity body = zox_get_child_by_id(world, zox_tst_guards_npc, zox_id(Body));
    entity_array_d* slots = get_equip_slots_in_children(world, body, zox_id(EquipSlot));
    const int count = (int) slots->size;
    int empty = 0;
    for (int k = 0; k < count; k++) {
        empty += !zox_valid(zox_get_link(world, slots->data[k], DataLink));
    }
    dispose_entity_array_d(slots);
    zox_log("[tst] [metric] town_guards a guard's gear slots [%i], [%i] empty", count, empty);
    zox_tst_check(count > 10 && empty == 2, "the guard's [%i] gear slots have [%i] empty, not its backpack's and other hand's", count, empty);
}

// guard_view: a guard by the player in the void, the camera on it
byte zox_tst_guard_view_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity realm = zox_get_link(world, character, RealmLink);
    if (!zox_valid(zox_tst_guards_npc)) {
        zox_each_link(world, realm, CharacterLinks, meta) {
            if (zox_has(meta, Guard)) {
                zox_tst_guards_npc = spawn_character3_npc(world, meta, realm, 0, 1000, 1, 0,
                    float3_add(zox_tst_void_spot, (float3) { 3, 0, 0 }), quaternion_identity, NULL);
                zox_add(zox_tst_guards_npc, DisableMovement);
                zox_add(zox_tst_guards_npc, DisableGravity);
                // no terrain to collide with or aim at (as the void player)
                zox_remove(zox_tst_guards_npc, InsideBlock);
                zox_remove(zox_tst_guards_npc, TerrainLink);
                zox_delete_safe(zox_get_link(world, zox_tst_guards_npc, RaycasterLink));
            }
        }
        zox_tst_check(zox_valid(zox_tst_guards_npc), "the realm has no guard");
        return !zox_valid(zox_tst_guards_npc);
    }
    zox_tst_waiting = "the guard dressed, then shot";
    if (!zox_tst_guards_dressed(world, zox_tst_guards_npc) || zox_screenshot_request[0]) {
        return 0;
    }
    // settled a second, a shot from its front then its back
    const int shot = ++zox_tst_guards_frames / 60;
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    if (zox_valid(camera)) {
        const float3 middle = float3_add(zox_getv(zox_tst_guards_npc, Position3D), (float3) { 0, 0, 0 });
        const float3 eye = float3_add(middle, (float3) { 0.3f, 0.15f, shot < 2 ? 0.9f : -0.9f });
        if (zox_get_parent(world, camera)) {
            zox_set_parent(world, camera, 0);
        }
        zox_setv(camera, Position3D, eye);
        zox_setv(camera, Rotation3D, camera_look_at(eye, middle));
    }
    if (zox_tst_guards_frames == 60 || zox_tst_guards_frames == 180) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s",
            zox_tst_path(shot < 2 ? "front.bmp" : "back.bmp"));
    }
    return zox_tst_guards_frames > 200;
}

void zox_tsts_town_guards(ecs* world) {
    zox_tst_add("town_guards", zox_tst_town_guards_ready, zox_tst_town_guards_check, 180);
    zox_tst_set_setup("town_guards", NULL, 1);
    zox_tst_set_app("town_guards");
    zox_tst_add("guard_view", zox_tst_guard_view_ready, zox_tst_town_guards_check, 120);
    zox_tst_set_setup("guard_view", zox_tst_void_setup, 1);
    zox_tst_set_tool("guard_view");
}
