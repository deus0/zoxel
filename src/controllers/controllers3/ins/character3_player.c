// links a player's character to its player, realm and camera: a new one, or one its journal restored
void attach_character3_player(
    ecs *world,
    entity e,
    entity prefab,
    entity player,
    entity realm,
    entity terrain,
    lint seed,
    float3 position,
    float4 rotation,
    const char* name)
{
    entity camera = zox_get_link(world, player, CameraLink);
    byte render_disabled = 0;
    byte render_distance = 0;
    setup_character3(
        world,
        e,
        prefab,
        realm,
        terrain,
        seed,
        render_distance,
        render_disabled,
        position,
        rotation,
        name);
    zox_name("character3_player");
    movement_lock(world, e, movement_lock_chunk | movement_lock_bounds);
    // Player
    zox_link(world, e, PlayerLink, player);
    spawn_game_log(world, e, player);
    // camera
    zox_setv(camera, Target, e);
    zox_add(camera, AttachDirty);
    // New links
    zox_link(world, e, Player, player);
    zox_link(world, e, CameraLink, camera);
    zox_link(world, player, CharacterLink, e);
    zox_link(world, camera, CharacterLink, e);
}


entity spawn_character3_player(
    ecs *world,
    entity prefab,
    entity player,
    entity realm,
    entity terrain,
    lint seed,
    float3 position,
    float4 rotation,
    const char* name)
{
    zox_instance(prefab);
    attach_character3_player(world, e, prefab, player, realm, terrain, seed, position, rotation, name);
    return e;
}
