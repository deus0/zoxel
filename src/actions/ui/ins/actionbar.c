// 3D huds: close under the view, the same look nearer (Quest play tests: at 0.5m still a bit far)
#define actionbar3_distance 0.35f  // metres ahead of the head
#define actionbar3_drop 0.27f      // metres below it, 37.5 degrees down (doc/design/vr.md: 22 sat too high, Quest 2026-12-21)
#define actionbar3_height 0.021f   // metres tall (a menu's ~0.13 at 1.2 metres: about half its look)

// TODO: Just spawn tthis when player character first loads, add new state for that
entity spawn_menu_actions(
    ecs* world,
    entity player)
{
    entity canvas = zox_get_link(world, player, CanvasLink);
    entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(canvas)) {
        zox_loge("Character not found on canvas");
        return 0;
    }
    if (!zox_valid(character)) {
        zox_loge("Character not found on player");
        return 0;
    }
    entity old_menu = ui_open_child_by_id(world, canvas, zox_id(MenuActions));  // one popping out is passed over
    if (zox_valid(old_menu)) {
        return 0;
    }
    entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    byte action_index = zox_getv(character, ActionIndex);
    if (!zox_valid(actionbar)) {
        zox_loge("Actionbar Slots not found on player");
        return 0;
    }
    byte2 cells_size = (byte2) {
        10,
        1
    };
    byte label_font_size = 5 * ui_scale;
    int frame_size = ((default_frame_size / 4) * ui_scale);
    float2 position_anchor = (float2) {
        0.5f,
        0
    };
    int2 position = (int2) {
        0,
        frame_size * 0.5f
    };
    entity frame_id = zox_id(ActionFrame);
    entity e = spawn_datagrid_slots(
        world,
        prefab_window,
        prefab_frame_selectable,
        prefab_icon,
        prefab_label2,
        label_font_size,
        canvas,
        character,
        actionbar,
        cells_size,
        "",
        fill_color_frame_action,
        outline_color_frame_action,
        position_anchor,
        position,
        frame_id,
        zox_id(SkillIcon),
        action_index,
        (ClickEvent) { data_ui_action_event });
    zox_add(e, MenuActions);
    zox_add(e, TouchAvoid);
    // 3D: close under the face and small (Quest play test: too big and far)
    if (zox_huds3D) {
        zox_link(world, e, FollowTargetLink, zox_get_link(world, player, CameraLink));
        zox_setv(e, FollowOffset, ((float3) { 0, -actionbar3_drop, -actionbar3_distance }));
        zox_setv(e, Scale1, actionbar3_height);
    }
    spawn_castbar(world, e, character, frame_size, label_font_size);
    return e;
}
