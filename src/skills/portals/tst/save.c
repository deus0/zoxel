// tst: portal_save, a caster saved with its two portals and read back (saves/fun/tree), no game
//  - they come back its own: the same ids, slots, places, sizes, colours, each leading to the other, one of each
//  - on no land till their caster is, then on its (portal_land_system); no view, texture or land is in the save
//  - the skill's next ball is the one it was; a pair with one gone comes back as one, shut
//  - all in one frame: the systems that identify them, look at their walls and find their land are run at set times
//  - run: bash bsh/tst.sh portal_save --module skills
const float3 zox_tst_psv_at[2] = { { 6, 4, 3 }, { 3, 4, 6 } };
const float3 zox_tst_psv_normal[2] = { { -1, 0, 0 }, { 0, 0, -1 } };
ulong zox_tst_psv_ids[2];
float3 zox_tst_psv_places[2];

// writes the caster, deletes it and reads it back
static entity zox_tst_psv_reload(ecs* world, entity caster) {
    const char* path = zox_tst_path("portals.zox");
    FILE* file = fopen(path, "wb+");
    const byte wrote = file && save_tree_write(world, caster, file);
    zox_tst_check(wrote, "the caster didn't save");
    zox_delete(caster);
    zox_tst_check(!zox_tst_psk_portals(world), "[%i] portals outlived their caster", zox_tst_psk_portals(world));
    if (file) {
        rewind(file);
    }
    const entity loaded = wrote ? save_tree_read(world, file) : 0;
    if (file) {
        fclose(file);
    }
    remove(path);
    zox_tst_check(zox_valid(loaded), "the caster didn't load");
    return loaded;
}

static void zox_tst_psv_check_back(ecs* world, entity caster, byte slot, byte open) {
    const entity e = portal_cast_of(world, caster, slot);
    zox_tst_check(zox_valid(e), "portal [%i] didn't come back", slot);
    if (!zox_valid(e)) {
        return;
    }
    const float2 size = zox_getv(e, Size2);
    zox_tst_check(zox_has(e, ID) && zox_getv(e, ID) == zox_tst_psv_ids[slot], "portal [%i] has another id", slot);
    zox_tst_check(float3_distance(zox_getv(e, Position3D), zox_tst_psv_places[slot]) < 0.001f, "portal [%i] moved", slot);
    zox_tst_check(float3_dot(float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 }), zox_tst_psv_normal[slot]) > 0.999f,
        "portal [%i] turned", slot);
    zox_tst_check(size.x == portal_door_size.x && size.y == portal_door_size.y, "portal [%i] is [%.2f %.2f] big", slot, size.x, size.y);
    zox_tst_check(color_equals(zox_getv(e, Color), portal_cast_colors[slot]), "portal [%i] isn't its colour", slot);
    zox_tst_check(zox_has(e, PortalAttached) && zox_has(e, MeshGPULink), "portal [%i] isn't a whole one", slot);
    zox_tst_check(zox_get_link(world, e, PortalLink) == (open ? portal_cast_of(world, caster, !slot) : 0),
        "portal [%i] leads somewhere else", slot);
    zox_tst_check(!zox_get_link(world, e, TerrainLink), "portal [%i] is on land before its caster", slot);
}

// its walls looked at (portal_surface_system), the look before well over
static void zox_tst_psv_look(ecs* world, int looks) {
    const double time = zox_current_time;
    zox_current_time = time + portal_surface_rate * 2 * looks;
    zox_run(world, zox_id(portal_surface_system));
    zox_current_time = time;
}

byte zox_tst_portal_save_ready(ecs* world) {
    const int3 chunks[] = { { 0, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 1, zox_tst_psk_solid);
    entity caster = zox_new(), portals[2];
    zox_add(caster, Saver);
    assign_entity_id(world, caster);
    zox_link(world, caster, TerrainLink, terrain);
    const entity skill = spawn_user_skill(world, caster, prefab_skill_portal);
    zox_setv(skill, PortalSlot, 1);
    for (byte i = 0; i < 2; i++) {
        portals[i] = portal_cast_open(world, caster, i, terrain, zox_tst_psv_at[i], zox_tst_psv_normal[i], float3_scale(zox_tst_psv_normal[i], -1));
        zox_tst_check(zox_valid(portals[i]), "portal [%i] had no room", i);
        if (!zox_valid(portals[i])) {
            return 1;
        }
    }
    zox_run(world, zox_id(save_identify_system));
    for (byte i = 0; i < 2; i++) {
        zox_tst_psv_ids[i] = zox_has(portals[i], ID) ? zox_getv(portals[i], ID) : 0;
        zox_tst_psv_places[i] = zox_getv(portals[i], Position3D);
        zox_tst_check(zox_tst_psv_ids[i], "portal [%i] has no id to save", i);
    }
    const ulong skill_id = zox_has(skill, ID) ? zox_getv(skill, ID) : 0;
    zox_tst_check(skill_id, "the skill has no id to save");
    // twice: what one load adds the next would show
    for (int i = 0; i < 2; i++) {
        caster = zox_tst_psv_reload(world, caster);
        if (!zox_valid(caster)) {
            return 1;
        }
        zox_tst_check(zox_tst_psk_portals(world) == 2, "[%i] portals came back, not 2", zox_tst_psk_portals(world));
        zox_tst_psv_check_back(world, caster, 0, 1);
        zox_tst_psv_check_back(world, caster, 1, 1);
    }
    const entity back = resolve_entity_id(world, skill_id);
    zox_tst_check(zox_valid(back) && zox_getv(back, PortalSlot) == 1, "the skill's next ball isn't the one it was");
    // on no land they wait, on their caster's they stay
    zox_run(world, zox_id(portal_land_system));
    zox_tst_psv_look(world, 1);
    zox_tst_check(zox_tst_psk_portals(world) == 2, "on no land, [%i] portals are left, not 2", zox_tst_psk_portals(world));
    zox_link(world, caster, TerrainLink, terrain);
    zox_run(world, zox_id(portal_land_system));
    zox_tst_psv_look(world, 2);
    for (byte i = 0; i < 2; i++) {
        const entity e = portal_cast_of(world, caster, i);
        zox_tst_check(zox_valid(e) && zox_get_link(world, e, TerrainLink) == terrain, "portal [%i] isn't on its caster's land", i);
    }
    // one gone, the other comes back shut
    const entity red = portal_cast_of(world, caster, 1);
    if (zox_valid(red)) {
        zox_delete(red);
    }
    caster = zox_tst_psv_reload(world, caster);
    if (zox_valid(caster)) {
        zox_tst_check(zox_tst_psk_portals(world) == 1, "one gone, [%i] came back", zox_tst_psk_portals(world));
        zox_tst_psv_check_back(world, caster, 0, 0);
        zox_delete(caster);
    }
    return 1;
}
