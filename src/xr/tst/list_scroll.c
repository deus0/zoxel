// tst: xr_list_scroll, a 3D window's list scrolls by the stick of the hand whose ray is on it (as a mouse wheel), no
//  navigator (the rays' default)
//  - a window list of 12 rows, 4 shown, ahead; the right hand's ray on its second row, its stick down: the list
//      scrolls down, a row a step; the stick let go: it stops
//  - the trigger held on its scrollbar, the ray moved down it: the list scrolls down
//  - run: bash bsh/tst.sh xr_list_scroll
#define zox_tst_xr_scroll_rows 12
int zox_tst_xr_scroll_stage = 0;
int zox_tst_xr_scroll_frames = 0;
entity zox_tst_xr_scroll_list = 0;
byte zox_tst_xr_scroll_pointed = 0;
int zox_tst_xr_scroll_start = 0;        // its start, the stick held
int zox_tst_xr_scroll_after = 0;        // and some frames after it's let go
int zox_tst_xr_scroll_dragged = 0;      // its scrollbar's handle dragged down by the ray

static inline void zox_tst_xr_scroll_next() {
    zox_tst_xr_scroll_stage++;
    zox_tst_xr_scroll_frames = 0;
}

// the right hand pointed at a list's scrollbar, along it by fraction (0.5 its top, -0.5 its bottom)
static inline void zox_tst_xr_scroll_point_bar(ecs* world, entity list, float fraction) {
    const entity bar = zox_get_child_by_id(world, zox_get_link(world, list, ScrollviewLink), zox_id(Scrollbar));
    const entity canvas = zox_get_parent_by_id(world, bar, zox_id(Canvas3));
    if (!zox_valid(bar) || !zox_valid(canvas)) {
        return;
    }
    const float2 at = zox_getv(bar, Position2);
    const float height = zox_getv(bar, LayoutSize).y / (float) zox_getv(canvas, LayoutSize).y;
    zox_tst_xr_point_at(world, canvas, (float2) { at.x, at.y + fraction * height });
}

byte zox_tst_xr_list_scroll_ready(ecs* world) {
    const entity player = zox_players[0];
    if (!zox_valid(xr_camera) || !zox_valid(player) || !zox_valid(zox_get_link(world, player, CanvasLink))) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    zox_tst_xr_scroll_frames++;
    const entity list = zox_tst_xr_scroll_list;
    switch (zox_tst_xr_scroll_stage) {
        case 0: {
            // A past the start menu (its rays are off on it), the main menu closed: the list alone ahead
            zox_tst_waiting = "the main menu";
            const entity menu = zox_get_child_by_id(world, zox_get_link(world, player, CanvasLink), zox_id(MenuMain));
            xr_script_buttons[zox_btn_a] = zox_tst_xr_scroll_frames > 30 && zox_tst_xr_scroll_frames % 30 < 3;
            if (!zox_valid(menu)) {
                return 0;
            }
            xr_script_buttons[zox_btn_a] = 0;
            zox_delete(menu);
            SpawnListElement rows[zox_tst_xr_scroll_rows];
            for (int i = 0; i < zox_tst_xr_scroll_rows; i++) {
                rows[i] = (SpawnListElement) { .text = "Row", .type = list_element_type_button };
            }
            zox_tst_xr_scroll_list = spawn_window_list(world, prefab_window, player, "Rows", 24, 18,
                (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half,
                byte2_single(4), NULL, rows, zox_tst_xr_scroll_rows, 4).y;
            zox_tst_xr_scroll_next();
            return 0;
        }
        case 1: {
            zox_tst_waiting = "the right hand's ray on the list";
            const entity row = zox_get_child_by_id(world, list, zox_id(Button));
            if (!zox_valid(row) || zox_tst_xr_scroll_frames < 10) {
                return 0;
            }
            zox_tst_xr_menu_point_at(world, row);
            const entity target = zox_tst_xr_menu_ray_target(world);
            if (is_ui_within(world, target, list)) {
                zox_tst_xr_scroll_pointed = 1;
                xr_sim_script_stick = (float2) { 0, -1 };
                zox_tst_xr_scroll_next();
            }
            return 0;
        }
        case 2:
            zox_tst_waiting = "the stick to scroll the list";
            zox_tst_xr_scroll_start = zox_getv(list, ListStart);
            if (zox_tst_xr_scroll_start > 0 || zox_tst_xr_scroll_frames > 120) {
                xr_sim_script_stick = float2_zero;
                zox_tst_xr_scroll_next();
            }
            return 0;
        case 3:
            zox_tst_waiting = "the list to stop";
            zox_tst_xr_scroll_after = zox_getv(list, ListStart);
            if (zox_tst_xr_scroll_frames > 60) {
                zox_tst_xr_scroll_next();
            }
            return 0;
        case 4:
            // the trigger held on its scrollbar's track near the top, the ray then down to its bottom
            zox_tst_waiting = "the ray to drag the scrollbar";
            xr_script_buttons[zox_btn_rt] = zox_tst_xr_scroll_frames >= 10;
            zox_tst_xr_scroll_point_bar(world, list, zox_tst_xr_scroll_frames < 20 ? 0.4f : -0.45f);
            zox_tst_xr_scroll_dragged = zox_getv(list, ListStart);
            if (zox_tst_xr_scroll_frames > 50) {
                xr_script_buttons[zox_btn_rt] = 0;
                xr_script_point_on[xr_hand_right] = 0;
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_list_scroll_check(ecs* world) {
    zox_tst_check(zox_tst_xr_scroll_pointed, "the right hand's ray never reached the list");
    zox_tst_check(!zox_has(xr_controllers[xr_hand_right], DeviceNavigator) &&
        !zox_valid(zox_get_child_by_id(world, xr_controllers[xr_hand_right], zox_id(DeviceNavigator))),
        "the right hand has a navigator");
    zox_tst_check(zox_tst_xr_scroll_start == 1, "the stick scrolled the list to [%i], not [1]", zox_tst_xr_scroll_start);
    zox_tst_check(zox_tst_xr_scroll_after == zox_tst_xr_scroll_start, "the list scrolled on to [%i] after the stick was let go",
        zox_tst_xr_scroll_after);
    zox_tst_check(zox_tst_xr_scroll_dragged > zox_tst_xr_scroll_after + 2, "the ray dragged the scrollbar to [%i], from [%i]",
        zox_tst_xr_scroll_dragged, zox_tst_xr_scroll_after);
}

void zox_tst_xr_list_scroll_setup() {
    zox_tst_xr_sim_setup();
    xr_navigating = 0;
}

void zox_tsts_xr_list_scroll(ecs* world) {
    zox_tst_add("xr_list_scroll", zox_tst_xr_list_scroll_ready, zox_tst_xr_list_scroll_check, 60);
    zox_tst_set_setup("xr_list_scroll", zox_tst_xr_list_scroll_setup, 1);
}
