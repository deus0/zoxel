// tst: right_click, a mouse's right click on bare entities, player3d_trigger_system run by itself
//  - a character that uses things (TriggerActionB) is told to
//  - one without it is left as it was (zeland's bear crashed, 2026-12-26)
//  - run: bash bsh/tst.sh right_click
static void zox_tst_right_click_check(ecs* world) {
    const entity player = zox_new(), mouse = zox_new(), pointer = zox_new(), camera = zox_new();
    zox_add(player, Player);
    zox_setv(player, PlayerState, zox_player_state_playing);
    zox_add(mouse, Device);
    zox_set_parent(world, mouse, player);
    zox_setv(pointer, ZevicePointer, 0);
    byte pressed = 0;
    devices_set_pressed_this_frame(&pressed, 1);
    zox_setv(pointer, ZevicePointerRight, pressed);
    zox_set_parent(world, pointer, mouse);
    zox_setv(camera, CameraState, zox_camera_state_third_person);
    zox_set_link(world, player, CameraLink, camera);
    entity characters[2];
    for (int i = 0; i < 2; i++) {
        const entity e = characters[i] = zox_new();
        zox_add(e, Character3);
        zox_setv(e, TriggerActionA, 0);
        if (i == 0) {
            zox_setv(e, TriggerActionB, 0);
        }
        zox_set_link(world, player, CharacterLink, e);
        zox_run(world, zox_id(player3d_trigger_system));
    }
    zox_tst_check(zox_getv(characters[0], TriggerActionB) == 1, "a right click didn't reach the character");
    zox_tst_check(!zox_has(characters[1], TriggerActionB), "a character that uses nothing was told to");
    zox_tst_check(!zox_getv(characters[0], TriggerActionA) && !zox_getv(characters[1], TriggerActionA), "a right click attacked");
    zox_delete(player);
    zox_delete(camera);
    zox_delete(characters[0]);
    zox_delete(characters[1]);
}
