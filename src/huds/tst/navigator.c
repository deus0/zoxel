// a gamepad scripted by tests (zox_tst_spawn_pad, its buttons pressed in the inputs phase by zox_tst_pad_system), and
//  its stages: navigator_grid here, the game's navigator (gam/zoxel/tst/huds), other modules' gamepad tests
entity zox_tst_pad = 0;
byte zox_tst_pad_held[zox_btn_rt + 1];              // by button type (zox_btn_*)
float2 zox_tst_pad_stick = { 0, 0 };    // the left stick, as SDL has it
float2 zox_tst_pad_look = { 0, 0 };     // the right one, of a pad given one (spawn_zevice_stick)
int zox_tst_nav2_stage = 0;
int zox_tst_nav2_frames = 0;
int zox_tst_nav2_grid_first = -1;       // navigator_grid: the selection's place in its window's NavigationElements
int zox_tst_nav2_grid_right = -1;       // after the stick right
int zox_tst_nav2_grid_down = -1;        // after the stick down
int zox_tst_nav2_grid_columns = 0;

// the gamepad's selection's place among a window's NavigationElements, -1 not in it
static inline int zox_tst_nav2_grid_index(ecs* world, entity window) {
    const entity target = zox_valid(zox_tst_pad) ? zox_getv(zox_tst_pad, Target) : 0;
    entity elements[256];
    const uint count = zox_valid(window) ? zox_get_children_by_id_recursive(world, window, elements, 256, zox_id(NavigationElement), 0) : 0;
    for (uint i = 0; i < count; i++) {
        if (elements[i] == target) {
            return (int) i;
        }
    }
    return -1;
}

// the scripted buttons into the gamepad's zevices, pressed or released this frame on a change
void zox_tst_pad_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    if (!zox_valid(zox_tst_pad)) {
        return;
    }
    byte any = 0;
    iter it2 = zox_children(world, zox_tst_pad);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity e2 = it2.entities[j];
            if (!zox_has(e2, ZeviceButton) || zox_has(e2, ZeviceBumper)) {
                continue;
            }
            const byte type = zox_getv(e2, DeviceButtonType);
            const byte held = type < sizeof(zox_tst_pad_held) && zox_tst_pad_held[type];
            const byte old = zox_getv(e2, ZeviceButton);
            const byte was = devices_get_pressed(old);
            byte next = 0;
            if (!was && held) {
                devices_set_pressed_this_frame(&next, 1);
            }
            if (was && !held) {
                devices_set_released_this_frame(&next, 1);
            }
            if (held) {
                devices_set_is_pressed(&next, 1);
            }
            if (next != old) {
                zox_setm(e2, ZeviceButton, next);
            }
            any |= held;
        }
    }
    {
        iter it3 = zox_children(world, zox_tst_pad);
        while (zox_children_next(it3)) {
            for (int j = 0; j < it3.count; j++) {
                if (zox_has(it3.entities[j], ZeviceStick)) {
                    const byte right = zox_getv(it3.entities[j], DeviceButtonType) == zox_device_stick_right;
                    zox_setm(it3.entities[j], ZeviceStick, right ? zox_tst_pad_look : zox_tst_pad_stick);
                }
            }
        }
        any |= zox_tst_pad_stick.x != 0 || zox_tst_pad_stick.y != 0 || zox_tst_pad_look.x != 0 || zox_tst_pad_look.y != 0;
    }
    zox_setm(zox_tst_pad, DeviceHasInput, any);
    zox_sys_on_end();
} zoxd_system(zox_tst_pad_system);

// a gamepad of the player's, no SDL behind it (prefab_gamepad's SdlGameController would be closed, it deleted), as a
//  headset's controllers are made: a device, a Gamepad, a navigator, its buttons and stick
entity zox_tst_spawn_pad(ecs* world, entity player) {
    const entity e = zox_ins(world, prefab_device);
    zox_set_unique_name(e, "tst_gamepad");
    zox_add(e, Gamepad);
    zox_setv(e, Target, 0);
    prefab_add_navigator(world, e);
    zox_set_parent(world, e, player);
    const byte buttons[] = { zox_btn_a, zox_btn_b, zox_btn_y, zox_btn_lb, zox_btn_rb, zox_btn_lt, zox_btn_rt, zox_btn_start };
    for (byte i = 0; i < sizeof(buttons); i++) {
        spawn_device_button(world, prefab_zevice_button, e, buttons[i], i);
    }
    spawn_zevice_stick(world, e, 0, 0);
    return e;
}

static inline void zox_tst_nav2_next() {
    zox_tst_nav2_stage++;
    zox_tst_nav2_frames = 0;
}

// tst: navigator_grid, a gamepad's stick steps a grid (element_navigation_system): a window of 4 x 3 frames on the
//  standalone UI canvas, their icons NavigationElements as a datagrid's; laid out, the first selected, one-frame stick
//  impulses right one along and down a row (4), shorter than the held-stick repeat, each waited on its move; the
//  stick's x as SDL's (right is -x); the selected icon's tooltip under it (tooltip_position_system), not at the
//  still mouse
#define zox_tst_nav2_grid_size ((byte2) { 4, 3 })
entity zox_tst_nav2_grid = 0;
int2 zox_tst_nav2_tip_off = { 999, 999 };   // the tooltip's top right from the selected icon's bottom right

static entity zox_tst_nav2_grid_spawn(ecs* world, entity canvas) {
    const byte2 cells = zox_tst_nav2_grid_size;
    const int frame = 32;
    const int2 size = calculate_grid_size(cells, frame, byte2_single(2), byte2_single(4));
    const entity3 e3 = spawn_window_grid(world, prefab_window, canvas, "Grid", int2_zero, size, float2_half, 8,
        (byte2) { 4, 2 }, NULL);
    zox_setv(e3.z, GridSize, cells);
    zox_setv(e3.z, GridPadding, byte2_single(2));
    zox_setv(e3.z, GridMargins, byte2_single(4));
    entity first = 0;
    for (int i = 0; i < cells.x * cells.y; i++) {
        const entity3 spawn = spawn_frame(world, prefab_frame, prefab_icon, 0, e3.z, int2_zero, int2_single(frame),
            int2_single(frame - 8), 0, i);
        zox_add(spawn.y, NavigationElement);
        zox_add_tooltip_text(world, spawn.y, "a cell");
        if (!first) {
            first = spawn.y;
        }
    }
    zox_tst_nav2_grid = e3.x;
    return first;
}

byte zox_tst_navigator_grid_ready(ecs* world) {
    if (zox_tst_nav2_stage == 0) {
        if (!zox_tst_ui_fixture_canvas(world)) {
            return 0;
        }
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        zox_remove(zox_tst_pad, Disabled);
        zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
        zox_tst_nav2_next();
        return 0;
    }
    const entity player = dbg_player;
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const int f = ++zox_tst_nav2_frames;
    zox_tst_progress(zox_tst_nav2_stage * 1000 + f);
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
    zox_tst_pad_stick = float2_zero;
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const int index = zox_tst_nav2_grid_index(world, zox_tst_nav2_grid);
    static entity first = 0;
    static zox_tst_ui_settle settle;
    // each step waits on its state, a 60 frame cap: the checks then say what's wrong
    const byte capped = f >= 60;
    switch (zox_tst_nav2_stage) {
        case 1:
            zox_tst_waiting = "the grid fixture";
            first = zox_tst_nav2_grid_spawn(world, canvas);
            break;
        case 2:
            zox_tst_waiting = "the grid laid out";
            if (!zox_tst_ui_settled(world, canvas, first, &settle) && !capped) {
                return 0;
            }
            raycaster_select_element(world, zox_tst_pad, first);
            break;
        case 3:
            zox_tst_waiting = "the grid's first icon selected";
            if (index < 0 && !capped) {
                return 0;
            }
            zox_tst_nav2_grid_first = index;
            zox_tst_pad_stick = (float2) { -1, 0 };     // one frame right
            break;
        case 4:
            zox_tst_waiting = "the stick right to move the selection";
            if (index == zox_tst_nav2_grid_first && !capped) {
                return 0;
            }
            zox_tst_nav2_grid_right = index;
            break;
        case 5:
            // the navigator let go of the last move (a neutral stick), as a player's stick between moves
            zox_tst_waiting = "the navigator released";
            if (zox_getv(zox_tst_pad, NavigatorState) && !capped) {
                return 0;
            }
            zox_tst_pad_stick = (float2) { 0, -1 };     // one frame down
            break;
        case 6:
            zox_tst_waiting = "the stick down to move the selection";
            if (index == zox_tst_nav2_grid_right && !capped) {
                return 0;
            }
            zox_tst_nav2_grid_down = index;
            break;
        default: {
            zox_tst_waiting = "the tooltip under the selected icon";
            const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
            const entity icon = zox_getv(zox_tst_pad, Target);
            if (!zox_tst_ui_settled(world, canvas, tooltip, &settle) && !capped) {
                return 0;
            }
            CanvasViewport viewport;
            if (zox_valid(tooltip) && zox_valid(icon) && get_canvas_viewport(world, canvas, &viewport) &&
                zox_has(tooltip, Position2) && zox_has(icon, Position2)) {
                const int4 t = get_element_pointer_bounds(world, &viewport, tooltip, zox_getv(tooltip, Position2), zox_getv(tooltip, LayoutSize));
                const int4 b = get_element_pointer_bounds(world, &viewport, icon, zox_getv(icon, Position2), zox_getv(icon, LayoutSize));
                zox_tst_nav2_tip_off = (int2) { t.y - b.y, t.w - b.z };
            }
            return 1;
        }
    }
    zox_tst_nav2_next();
    return 0;
}

void zox_tst_navigator_grid_check(ecs* world) {
    (void) world;
    const int columns = zox_tst_nav2_grid_size.x;
    zox_log("[tst] navigator_grid: selected at [%i], right [%i], down [%i]", zox_tst_nav2_grid_first,
        zox_tst_nav2_grid_right, zox_tst_nav2_grid_down);
    zox_tst_check(zox_tst_nav2_grid_first == 0, "the first icon isn't selected [%i]", zox_tst_nav2_grid_first);
    zox_tst_check(zox_tst_nav2_grid_right == 1, "the stick right went to [%i], not [1]", zox_tst_nav2_grid_right);
    zox_log("[tst] navigator_grid: the tooltip's top right from the icon's bottom right [%i %i]", zox_tst_nav2_tip_off.x, zox_tst_nav2_tip_off.y);
    zox_tst_check(abs(zox_tst_nav2_tip_off.x) <= 3 && zox_tst_nav2_tip_off.y <= 0 && zox_tst_nav2_tip_off.y >= -8,
        "the tooltip isn't under the selected icon [%i %i]", zox_tst_nav2_tip_off.x, zox_tst_nav2_tip_off.y);
    zox_tst_check(zox_tst_nav2_grid_down == 1 + columns, "the stick down went to [%i], not a row down [%i]",
        zox_tst_nav2_grid_down, 1 + columns);
}

// tst: navigator_shift_pointer, RT steps the game menus only for a player navigating (a DeviceNavigator): an XR hand's
//  ray, its navigator off, clicks with its trigger instead (navigator_shift_system)
//  - a taskbar with one frame, its ui open: RT moves into it (navigator_opened); without the navigator it doesn't
static byte zox_tst_navigator_shift_pointer_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_navigator_shift_pointer_check(ecs* world) {
    const entity canvas = zox_new();
    const entity menu = zox_new();
    zox_add(menu, MenuMain);
    zox_set_parent(world, menu, canvas);
    const entity taskbar = zox_new();
    zox_add(taskbar, Taskbar);
    zox_set_parent(world, taskbar, canvas);
    const entity body = zox_new();
    zox_add(body, WindowBody);
    zox_set_parent(world, body, taskbar);
    const entity frame = zox_new();
    zox_setv(frame, TaskbarWindowID, zox_id(MenuMain));
    zox_setv(frame, ChildIndex, 0);
    zox_setv(frame, ActiveState, 1);
    zox_set_parent(world, frame, body);
    const entity player = zox_new();
    zox_add(player, Player);
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    zox_setv(player, PlayerState, zox_player_state_paused);
    zox_set_link(world, player, CanvasLink, canvas);
    const entity hand = zox_new();
    zox_add(hand, Device);
    zox_setv(hand, Target, 0);
    zox_set_parent(world, hand, player);
    const entity rt = zox_new();
    zox_setv(rt, DeviceButtonType, zox_btn_rt);
    byte pressed = 0;
    devices_set_pressed_this_frame(&pressed, 1);
    zox_setv(rt, ZeviceButton, pressed);
    zox_set_parent(world, rt, hand);
    navigator_opened = 0;
    zox_run(world, zox_id(navigator_shift_system));
    zox_tst_check(!navigator_opened, "a pointer's RT (no navigator) stepped the game menus");
    zox_add(hand, DeviceNavigator);
    zox_run(world, zox_id(navigator_shift_system));
    zox_tst_check(navigator_opened == menu, "a navigator's RT didn't step into the open ui");
    navigator_opened = 0;
    zox_delete(player);
    zox_delete(canvas);
}

// tst: navigator_skip, the game menus' first ui that doesn't open (the mirror before its character's mesh is made:
//  the 2D navigator test's Y opened nothing, and RT kept on at it) is passed for the next (navigator_open_first)
static entity zox_tst_navigator_skip_spawn(ecs* world, entity player) {
    (void) world;
    (void) player;
    return 0;
}

static byte zox_tst_navigator_skip_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_navigator_skip_check(ecs* world) {
    const entity canvas = zox_new();
    const entity menu = zox_new();
    zox_add(menu, MenuMain);
    zox_set_parent(world, menu, canvas);
    const entity taskbar = zox_new();
    zox_add(taskbar, Taskbar);
    zox_set_parent(world, taskbar, canvas);
    const entity body = zox_new();
    zox_add(body, WindowBody);
    zox_set_parent(world, body, taskbar);
    for (int i = 0; i < 2; i++) {
        const entity frame = zox_new();
        zox_setv(frame, TaskbarWindowID, i ? zox_id(MenuMain) : zox_id(MenuMirror));
        zox_setv(frame, SpawnWindowEvent, &zox_tst_navigator_skip_spawn);
        zox_setv(frame, ChildIndex, i);
        zox_setv(frame, ActiveState, i);
        zox_set_parent(world, frame, body);
    }
    const entity player = zox_new();
    zox_set_link(world, player, CanvasLink, canvas);
    navigator_opened = 0;
    navigator_open_first(world, player);
    zox_tst_check(navigator_opened == menu, "the first ui didn't open and the next wasn't moved into");
    navigator_opened = 0;
    zox_delete(player);
    zox_delete(canvas);
}

void zox_tsts_navigator(ecs* world) {
    zox_tst_add("navigator_skip", zox_tst_navigator_skip_ready, zox_tst_navigator_skip_check, 10);
    zox_tst_add("navigator_shift_pointer", zox_tst_navigator_shift_pointer_ready, zox_tst_navigator_shift_pointer_check, 10);
    zox_tst_add("navigator_grid", zox_tst_navigator_grid_ready, zox_tst_navigator_grid_check, 120);
    zox_tst_huds_set_app("navigator_grid");
    // before the main thread readers in zoxp_spawn (navigator_shift_system), no merge between them: it writes in
    //  place, as gamepad_extract_system does
    zox_system_1(zox_tst_pad_system, zoxp_begin, 0);
}
