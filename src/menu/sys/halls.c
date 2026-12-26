// the menu realm's halls and who walks them, once its blocks have their indexes
//  - its chunks aren't Savers: voxels there as they spawn, then lit, their only step
//  - the walker goes round the halls (ai's route); its eyes are its child, which the menu's camera follows, eased
//    (follow_pose_system). A headset's camera isn't touched: it stays where the menu put it, the walker passing by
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
    const entity kind = zox_get_link(world, realm, CharacterLinks);
    float3 position = menu_route_position(0);
    position.y += 0.5f;
    position.z = main_menu_camera_position.z;   // in the camera's hall, walking its way
    const entity e = spawn_character3_npc(world, kind, realm, halls, 0, 0, !zox_xr_active, position,
        quaternion_from_euler((float3) { 0, M_PI, 0 }), NULL);
    follow_target(world, e, places[0], default_npc_follow_distance);
    zox_setv(e, MoveSpeed, menu_walker_speed);
    zox_remove(e, Jumper);      // no hops: the camera bobs with it
    const entity camera = zox_get_link(world, zox_players[0], CameraLink);
    if (zox_has(camera, CameraVignette)) {
        zox_setv(camera, CameraVignette, menu_realm_vignette);
    }
    if (zox_xr_active) {
        return;
    }
    const entity eyes = zox_new();
    zox_set_parent(world, eyes, e);
    zox_setv(eyes, Position3D, position);
    zox_setv(eyes, Rotation3D, quaternion_identity);
    float block_scale = 1;
    float3 bounds = float3_zero;
    get_model_bounds(world, zox_get_link(world, kind, ModelLink), &block_scale, &bounds);
    zox_setv(eyes, LocalPosition3D, ((float3) { 0, menu_walker_eyes - bounds.y, 0 }));
    zox_setv(eyes, LocalRotation3D, quaternion_from_euler((float3) { 0, M_PI, 0 }));     // a camera looks down -z
    zox_link(world, camera, FollowTargetLink, eyes);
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
        const MenuBlocks blocks = { 1, 2, 3, 4, 6 };
        const entity torch = zox_get(e, BlockLinks)->value[blocks.torch - 1];
        for (int x = -1; x <= 0; x++) for (int y = -1; y <= 0; y++) for (int z = -1; z <= 0; z++) {
            const int3 position = { x, y, z };
            const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, halls, position, menu_chunk_depth);
            VoxelNode voxels = menu_chunk_voxels(position, &blocks);
            zox_set_ptr(chunk, VoxelNode, voxels);
            collapse_VoxelNode(&voxels);
            zox_setv(chunk, ChunkEntities, 0);
            BlockDatas datas = menu_chunk_torches(world, position, torch);
            zox_set_ptr(chunk, BlockDatas, datas);
            dispose_BlockDatas(&datas);
            zox_add(chunk, CanVodes);       // near enough, always
            zox_add(chunk, Generating);     // its light its only step (lights3/sys/generated.c)
        }
        spawn_menu_walker(world, e, halls);
    }
    zox_sys_on_end();
} zoxd_system(menu_halls_spawn_system);
