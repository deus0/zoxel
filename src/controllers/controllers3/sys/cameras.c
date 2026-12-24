// a first person camera on its character put on its head at once: only a skeleton's rebuild does it otherwise
//  (place_camera_head_system), and the mouse only pitches a camera on the head
static void camera_to_head(ecs* world, entity camera, entity character) {
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_valid(skeleton) ? camera_view_bone(world, skeleton) : 0;
    if (zox_valid(head)) {
        zox_setv(camera, LocalPosition3D, head_camera_offset(world, skeleton, head));
        zox_set_parent(world, camera, head);
    }
}

// a player's camera put in a mode on its character, its crosshair shown in first person only: which and when is the
//  game's (its eve/, i.e. gam/zoxel/eve/camera.c)
void set_player_camera_mode(ecs* world, entity player, byte mode) {
    const entity camera = zox_get_link(world, player, CameraLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(camera) || !zox_valid(character)) {
        return;
    }
    // flying free, it lands first (freeroam.c)
    if (zox_getv(camera, CameraState) == zox_camera_state_free) {
        zox_remove(camera, Roaming);
        attach_camera_to_character(world, camera, character);
    }
    set_camera_mode(world, camera, character, mode);
    if (mode == zox_camera_state_first_person) {
        camera_to_head(world, camera, character);
    }
    const entity crosshair = zox_get_child_by_id(world, zox_get_link(world, player, CanvasLink), zox_id(Crosshair));
    if (zox_valid(crosshair)) {
        zox_set_tag(crosshair, Invisible, mode != zox_camera_state_first_person);
    }
}
