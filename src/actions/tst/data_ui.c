// tst: action_data_ui, action slots activate on touch and move arbitrary data without becoming item-only
static byte zox_tst_action_data_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_action_data_check(ecs* world) {
    const entity player = zox_new();
    const entity character = zox_new();
    const entity canvas = zox_new();
    const entity mouse = zox_new();
    const entity window = zox_new();
    const entity scrollview = zox_new();
    const entity grid = zox_new();
    const entity slot = zox_new();
    const entity frame = zox_new();
    const entity icon = zox_new();
    const entity data = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    zox_set_link(world, character, PlayerLink, player);
    zox_set_link(world, player, CanvasLink, canvas);
    zox_setv(character, ActionIndex, 0);
    zox_add(mouse, DataMouse);
    zox_set_parent(world, mouse, canvas);
    zox_add(window, MenuActions);
    zox_set_parent(world, window, canvas);
    zox_set_link(world, window, ScrollviewLink, scrollview);
    zox_set_link(world, scrollview, ListUILink, grid);
    zox_add(frame, ActionFrame);
    zox_setv(frame, ChildIndex, 2);
    zox_setv(frame, ActiveState, 0);
    zox_set_parent(world, frame, grid);
    zox_set_parent(world, icon, frame);
    zox_set_link(world, icon, SlotLink, slot);
    zox_set_link(world, icon, DataLink, data);
    zox_set_link(world, slot, DataLink, data);

    zox_setv(player, DeviceMode, zox_device_mode_touchscreen);
    zox_setv(player, PlayerState, zox_player_state_playing);
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(zox_getv(character, ActionIndex) == 2, "touch didn't select the action's frame");
    zox_tst_check(!zox_get_link(world, mouse, DataLink) && zox_get_link(world, slot, DataLink) == data,
        "touch activation moved the action's data");

    zox_setv(player, PlayerState, zox_player_state_paused);
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(!zox_get_link(world, mouse, DataLink) && zox_get_link(world, slot, DataLink) == data,
        "a menu tap moved the action's data");
    zox_add(icon, HoldCompleted);
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(zox_get_link(world, mouse, DataLink) == data && !zox_get_link(world, slot, DataLink),
        "a completed menu hold didn't pick up the action's data");
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(!zox_get_link(world, mouse, DataLink) && zox_get_link(world, slot, DataLink) == data,
        "a completed menu hold didn't place the pointer's held data");
    zox_remove(icon, HoldCompleted);

    zox_setv(player, DeviceMode, zox_device_mode_keyboardmouse);
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(zox_get_link(world, mouse, DataLink) == data && !zox_get_link(world, slot, DataLink),
        "the action slot didn't release its arbitrary data");
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(!zox_get_link(world, mouse, DataLink) && zox_get_link(world, slot, DataLink) == data,
        "the action slot rejected its arbitrary data on placement");

    zox_add(slot, PickupDisabled);
    data_ui_action_event(world, (ClickEventData) { .clicker = player, .clicked = icon });
    zox_tst_check(zox_get_link(world, slot, DataLink) == data, "a fixed action slot allowed pickup");
}

void zox_tsts_action_data_ui(ecs* world) {
    (void) world;
    zox_tst_add("action_data_ui", zox_tst_action_data_ready, zox_tst_action_data_check, 10);
}
