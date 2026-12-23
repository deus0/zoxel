entity spawn_character2(
    ecs *world,
    entity prefab,
    float2 position)
{
    zox_instance(prefab);
    zox_add(e, PreInitialize);
    zox_setv(e, Position2, position);
    zox_setv(e, Scale1, 1);
    zox_setv(e, Brightness,
        0.8f + ((zox_rand() % 101) / 100.0f) * 0.6f);
    clone_texture_file_to_entity(
        world,
        e,
        "character2");
        // "taskbar_body");
    // TODO: Just use global material here
    guint2 shader = zox_getv(shader_textured2D, ShaderGPULink);
    guint gpu_material = spawn_gpu_material_program(shader);
    if (gpu_material) {
        zox_link(world, e, ShaderLink, shader_textured2D);
        zox_setv(e, MaterialGPULink, gpu_material);
    }
    return e;
}

// a character that falls and jumps, a platformer's: its gravity down, no drag in the air, its walk's push stops it
void set_character2_jumper(ecs* world, entity e, float gravity) {
    zox_remove(e, Frictioned);
    zox_setv(e, Gravity2D, ((float2) { 0, -gravity }));
    zox_setv(e, JumpState, jump_state_none);
    zox_setv(e, CanJump, 0);
    zox_setv(e, LandState, land_state_none);
    zox_setv(e, Jump, 0);
}
