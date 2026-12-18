entity dbg_cube;
entity dbg_cube_inspector;

void zox_dbg_spawn_cube(ecs *world, entity player) {
    // byte dbg_inspector = 1;
    float distance = 1;
    float scale = 0.25f;
    if (zox_valid(dbg_cube_inspector)) {
        zox_delete(dbg_cube_inspector);
        dbg_cube_inspector = 0;
    }
    if (zox_valid(dbg_cube)) {
        zox_log("+ Deleting [dbg_cube]");
        zox_delete(dbg_cube);
        dbg_cube = 0;
        return;
    }
    entity camera = zox_get_link(world, player, CameraLink);
    if (!zox_valid(camera)) {
        return;
    }
    zox_log("+ Testing [dbg_cube]");
    float3 position = zox_getv(camera, Position3D);
    float4 rotation = zox_getv(camera, Rotation3D);
    float3 spawn_position = move_along_direction(position, rotation, -distance);
    entity cube = spawn_cube(
        world,
        prefab_cube,
        spawn_position,
        scale);
    add_eternal_euler(world, cube, (float3) { 24, 24, 0 });
    zox_setv(cube, DestroyInTime, 15);
    dbg_cube = cube;
    inspect_entity(world, cube);
}

// an orientation check (control's cubes): a red cube above the view's middle, a blue one below, ahead of the camera;
//  a view drawn upside down shows them swapped
void zox_dbg_spawn_cubes_up_down(ecs* world, entity player) {
    const entity camera = zox_valid(player) ? zox_get_link(world, player, CameraLink) : 0;
    if (!zox_valid(camera)) {
        return;
    }
    const float3 position = zox_getv(camera, Position3D);
    const float4 rotation = zox_getv(camera, Rotation3D);
    const float3 ahead = move_along_direction(position, rotation, -1.5f);
    const float3 up = float4_rotate_float3(rotation, float3_up);
    for (byte i = 0; i < 2; i++) {
        const float3 at = float3_add(ahead, float3_scale(up, i ? -0.35f : 0.35f));
        const entity cube = spawn_cube(world, prefab_cube, at, 0.2f);
        zox_setv(cube, Color, i ? color_blue : color_red);
        zox_setv(cube, DestroyInTime, 60);
    }
}
