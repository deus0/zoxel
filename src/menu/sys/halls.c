// the menu realm's halls and who walks them, once its blocks have their indexes
//  - its chunks aren't Savers: voxels there as they spawn, then lit, their only step
//  - the walker, one of its people, goes round the halls (ai's route); the menu's camera is on its head, till they go (eve/_.c)
//    A headset's camera isn't touched: it stays where the menu put it, the walker passing by

// the menu realm's kind of a tag
static entity menu_kind(ecs* world, entity realm, entity tag) {
    entity found = 0;
    zox_each_link(world, realm, CharacterLinks, kind) {
        found = zox_has_id(kind, tag) ? kind : found;
    }
    return found;
}

// the walker's pal, a jelly: it floats after a spot ahead of them, out of step with their walk by its own strokes
static void spawn_menu_jelly(ecs* world, entity realm, entity halls, entity walker, float3 position, float4 rotation) {
    const float3 off = { menu_jelly_spot.x, menu_jelly_spot.y, menu_jelly_spot.z * (is_camera_positive_z ? 1 : -1) };
    const entity spot = zox_new();
    zox_set_parent(world, spot, walker);
    zox_setv(spot, LocalPosition3D, off);
    zox_setv(spot, Position3D, position);
    zox_setv(spot, Rotation3D, rotation);
    const entity e = spawn_character3_npc(world, menu_kind(world, realm, zox_id(CharacterJelly)), realm, halls, 0, 0, 0,
        float3_add(position, float4_rotate_float3(rotation, off)), rotation, NULL);
    float_begin(world, e, menu_jelly_height);
    follow_target(world, e, spot, 0);
    zox_remove(e, Jumper);
}

static void spawn_menu_walker(ecs* world, entity realm, entity halls) {
    entity places[menu_route_length];
    for (byte i = 0; i < menu_route_length; i++) {
        places[i] = zox_new();
        zox_set_parent(world, places[i], realm);
        zox_setv(places[i], Position3D, menu_route_position(i));
    }
    for (byte i = 0; i < menu_route_length; i++) {
        zox_link(world, places[i], RouteNext, places[(i + 1) % menu_route_length]);
    }
    const entity kind = menu_kind(world, realm, zox_id(Villager));
    float3 position = menu_route_position(0);
    position.y += 0.5f;
    position.z = main_menu_camera_position.z;   // in the camera's hall, walking its way
    const float4 rotation = quaternion_from_euler((float3) { 0, M_PI, 0 });
    const entity e = spawn_character3_npc(world, kind, realm, halls, 0, 0, 0, position, rotation, NULL);
    spawn_menu_jelly(world, realm, halls, e, position, rotation);
    follow_target(world, e, places[0], default_npc_follow_distance);
    zox_setv(e, Stroll, menu_walker_stroll);
    zox_remove(e, Jumper);      // no hops: the camera bobs with it
    const entity camera = zox_get_link(world, zox_players[0], CameraLink);
    if (zox_has(camera, CameraVignette)) {
        zox_setv(camera, CameraVignette, menu_realm_vignette);
    }
    if (zox_xr_active) {
        return;
    }
    seat_camera_on_character(world, camera, e);
}

void menu_halls_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateMenuHalls), counter);
        const entity halls = zox_get_link(world, e, TerrainLink);
        const int3 min = menu_chunks_min, max = menu_chunks_max;
        for (int x = min.x; x <= max.x; x++) for (int y = min.y; y <= max.y; y++) for (int z = min.z; z <= max.z; z++) {
            const int3 position = { x, y, z };
            const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, halls, position, menu_chunk_depth);
            VoxelNode tree = octree_leaf(0);
            ChunkBlocks blocks = { 0 };
            menu_chunk_voxels((chunk_voxels) { &tree, &blocks }, position, zox_get(e, BlockLinks));
            zox_set_ptr(chunk, VoxelNode, tree);
            zox_set_ptr(chunk, ChunkBlocks, blocks);
            collapse_VoxelNode(&tree);
            dispose_ChunkBlocks(&blocks);
            zox_setv(chunk, ChunkEntities, 0);
            BlockDatas datas = menu_chunk_datas(world, position, zox_get(e, BlockLinks));
            zox_set_ptr(chunk, BlockDatas, datas);
            dispose_BlockDatas(&datas);
            zox_add(chunk, CanVodes);       // near enough, always
            zox_add(chunk, Generating);     // its light its only step (lights3/sys/generated.c)
        }
        spawn_menu_walker(world, e, halls);
    }
    zox_sys_on_end();
} zoxd_system(menu_halls_spawn_system);
