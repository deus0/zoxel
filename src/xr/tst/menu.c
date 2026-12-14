// tst: xr_menu, the XR controllers drive the 3D menus as a player would on the simulator (--xr-sim)
//  - the start menu is a 3D label; A on the right controller (scripted) switches the device mode to the
//      controllers (gamepad) and opens the main menu, a 3D list (Canvas3) among the canvas's children
//  - navigation selects its first button; the right stick down (the navigating hand) moves it to the next
//  - screenshots it (tst/xr_menu.bmp): the panel ahead in both eyes, and the start label before (tst/xr_start.bmp)
//  - L3 and R3 together toggle the navigator (the fallback the tests began with) off: the rays point
//  - the right hand placed before Options, pointed ahead (xr_script_point, as the control pipe's hand and aim): its
//      ray selects it, its line drawn to it; the trigger (RT) clicks it, options open
//  - xr_menu_hands: no navigator (XR's default), the menu pointed at by virtual hands (xr_script_hands: hand tracking),
//      Options clicked by a pinch
//  - run: bash bsh/tst.sh xr_menu
int zox_tst_xr_menu_stage = 0;
int zox_tst_xr_menu_frames = 0;
entity zox_tst_xr_menu_first = 0;
entity zox_tst_xr_menu_second = 0;
byte zox_tst_xr_menu_opened = 0;
entity zox_tst_xr_menu_options = 0;
byte zox_tst_xr_menu_pointed = 0;       // the ray selected Options
float zox_tst_xr_menu_ray = 0;          // the ray's line, its length then
byte zox_tst_xr_menu_clicked = 0;       // RT opened the options menu
byte zox_tst_xr_menu_menu3 = 0;         // the main menu a Canvas3
byte zox_tst_xr_menu_first3 = 0;        // the first selected a 3D button
byte zox_tst_xr_menu_hands = 0;         // xr_menu_hands: pointed and pinched by virtual hands
byte zox_tst_xr_menu_toggled = 0;       // L3 R3 turned the navigator off

static inline void zox_tst_xr_menu_next() {
    zox_tst_xr_menu_stage++;
    zox_tst_xr_menu_frames = 0;
}

// the right hand placed a little before a 3D element, in the room (off the head: not turned in these tests), aimed ahead
// a point on a canvas3 (its local, as an element's Position2: a share of its size) in the world: its quad is its aspect
//  wide (layout3_system)
static inline float3 zox_tst_xr_canvas_point(ecs* world, entity canvas, float2 at) {
    const int2 size = zox_getv(canvas, LayoutSize);
    return float4x4_multiply_float3(zox_getv(canvas, TransformMatrix), (float3) { at.x * size.x / (float) size.y, at.y, 0 });
}

// the simulator's hands held ahead in the room (xr_sim_script_aims), aimed ahead till turned (zox_tst_xr_aim_at)
static inline void zox_tst_xr_aims_hold(void) {
    xr_sim_script_aims_on = 1;
    xr_sim_script_aims[xr_hand_left] = float3_add(xr_head_now_position, (float3) { -0.15f, -0.3f, -0.3f });
    xr_sim_script_aims[xr_hand_right] = float3_add(xr_head_now_position, (float3) { 0.15f, -0.3f, -0.3f });
    xr_sim_script_aim_rotations[xr_hand_left] = xr_sim_script_aim_rotations[xr_hand_right] = quaternion_identity;
}

// a held hand's aim turned at a world point, each frame: in a game the room rides the body, its turn the hand's world
//  turn without its aim's
static inline void zox_tst_xr_aim_at(ecs* world, byte hand, float3 point) {
    const entity e = xr_controllers[hand];
    const float4 world_turn = quaternion_rotate(zox_getv(e, Rotation3D), quaternion_inverse(xr_sim_script_aim_rotations[hand]));
    const float3 direction = float4_rotate_float3(quaternion_inverse(world_turn), float3_sub(point, zox_getv(e, Position3D)));
    xr_sim_script_aim_rotations[hand] = quaternion_from_to((float3) { 0, 0, -1 }, direction);
}

// the right hand pointed at a point on a canvas3 (its local, as an element's Position2)
static inline void zox_tst_xr_point_at(ecs* world, entity canvas, float2 at) {
    const float3 point = zox_tst_xr_canvas_point(world, canvas, at);
    const float4 roam = free_roam_rotation(&xr_roam);
    const float3 room = float4_rotate_float3(quaternion_inverse(roam), float3_sub(point, xr_roam.position));
    xr_script_point_place[1] = float3_add(float3_sub(room, xr_head_now_position), (float3) { 0, 0, 0.5f });
    xr_script_point_euler[1] = float3_zero;
    xr_script_point_on[1] = 1;
}

static inline void zox_tst_xr_menu_point_at(ecs* world, entity element) {
    zox_tst_xr_point_at(world, zox_get_parent_by_id(world, element, zox_id(Canvas3)), zox_getv(element, Position2));
}

// what the right hand's ray selected (its pointer's)
static inline entity zox_tst_xr_menu_ray_target(ecs* world) {
    const entity pointer = zox_get_child_by_id(world, xr_controllers[xr_hand_right], zox_id(ZevicePointer));
    return zox_valid(pointer) ? zox_getv(pointer, Target) : 0;
}

static inline entity zox_tst_xr_menu_target(ecs* world) {
    const entity right = xr_controllers[xr_hand_right];
    return zox_valid(right) ? zox_getv(right, Target) : 0;
}

byte zox_tst_xr_menu_ready(ecs* world) {
    const entity player = zox_players[0];
    if (!zox_valid(xr_camera) || !zox_valid(player)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuMain));
    zox_tst_xr_menu_frames++;
    switch (zox_tst_xr_menu_stage) {
        case 0:
            zox_tst_waiting = "the start menu";
            // its shot (tst/xr_start.bmp), the start label as the 2D one, a 3D twin
            if (zox_tst_xr_menu_frames == 25 && zox_valid(zox_get_link(world, player, MenuStart))) {
                remove(zox_tst_path("xr_start.bmp"));
                snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_start.bmp"));
            }
            if (zox_valid(zox_get_link(world, player, MenuStart)) && zox_tst_xr_menu_frames > 30) {
                xr_script_head_euler = float3_zero;
                xr_script_buttons[zox_btn_a] = 1;
                zox_tst_xr_menu_next();
            }
            return 0;
        case 1:
            zox_tst_waiting = "A to open the main menu";
            if (zox_tst_xr_menu_frames == 3) {
                xr_script_buttons[zox_btn_a] = 0;
            }
            if (zox_valid(menu)) {
                zox_tst_xr_menu_opened = 1;
                zox_tst_xr_menu_menu3 = zox_has(menu, Canvas3);
                xr_script_buttons[zox_btn_a] = 0;
                zox_tst_xr_menu_next();
                // virtual hands: no navigator (the default), its stick's stages skipped
                zox_tst_xr_menu_stage = zox_tst_xr_menu_hands ? 4 : 2;
            }
            return 0;
        case 2:
            zox_tst_waiting = "navigation to select the first button";
            zox_tst_xr_menu_first = zox_tst_xr_menu_target(world);
            zox_tst_xr_menu_first3 = zox_valid(zox_tst_xr_menu_first) && zox_has(zox_tst_xr_menu_first, Element3);
            if (zox_valid(zox_tst_xr_menu_first) && zox_tst_xr_menu_frames > 10) {
                xr_sim_script_stick = (float2) { 0, -1 };
                zox_tst_xr_menu_next();
            }
            return 0;
        case 3:
            zox_tst_waiting = "the stick to select the next button";
            zox_tst_xr_menu_second = zox_tst_xr_menu_target(world);
            if (zox_tst_xr_menu_second != zox_tst_xr_menu_first || zox_tst_xr_menu_frames > 120) {
                xr_sim_script_stick = float2_zero;
                zox_tst_xr_menu_next();
            }
            return 0;
        case 4:
            zox_tst_waiting = "the screenshot";
            if (zox_tst_xr_menu_frames == 60) {
                remove(zox_tst_path("xr_menu.bmp"));
                snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_menu.bmp"));
            }
            if (zox_tst_xr_menu_frames > 60 && !zox_screenshot_request[0]) {
                zox_tst_xr_menu_next();
            }
            return 0;
        case 5:
            zox_tst_waiting = "L3 R3 to toggle the navigator off";
            if (zox_tst_xr_menu_hands) {
                zox_tst_xr_menu_next();
                return 0;
            }
            xr_script_buttons[zox_btn_left_stick_push] = xr_script_buttons[zox_btn_right_stick_push] = zox_tst_xr_menu_frames < 4;
            if (!zox_has(xr_controllers[xr_hand_right], DeviceNavigator) && zox_tst_xr_menu_frames > 4) {
                zox_tst_xr_menu_toggled = 1;
                zox_tst_xr_menu_next();
            }
            return 0;
        case 6:
            zox_tst_waiting = "the hand's ray to select Options";
            xr_script_hands = zox_tst_xr_menu_hands;
            zox_tst_xr_menu_options = zox_tst_find_click(world, menu, &button_event_menu_options);
            if (zox_valid(zox_tst_xr_menu_options)) {
                zox_tst_xr_menu_point_at(world, zox_tst_xr_menu_options);
                if (zox_tst_xr_menu_ray_target(world) == zox_tst_xr_menu_options) {
                    zox_tst_xr_menu_pointed = 1;
                    zox_tst_xr_menu_next();
                }
            }
            return 0;
        case 7:
            zox_tst_waiting = zox_tst_xr_menu_hands ? "a pinch to click Options" : "the trigger to click Options";
            // the line a frame on (drawn from the last cast)
            if (zox_tst_xr_menu_frames == 2) {
                const float6 line = zox_getv(xr_hand_rays[xr_hand_right], LineData3D);
                zox_tst_xr_menu_ray = float3_distance((float3) { line.x, line.y, line.z }, (float3) { line.w, line.u, line.v });
            }
            xr_script_buttons[zox_btn_rt] = zox_tst_xr_menu_frames >= 3 && zox_tst_xr_menu_frames < 6;
            if (zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuOptions)))) {
                zox_tst_xr_menu_clicked = 1;
                xr_script_hands = 0;
                xr_script_point_on[xr_hand_right] = 0;
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_menu_check(ecs* world) {
    const entity player = zox_players[0];
    zox_tst_check(zox_tst_xr_menu_opened, "A didn't open the main menu");
    zox_tst_check(zox_tst_xr_menu_menu3, "the main menu isn't a 3D list");
    zox_tst_check(zox_getv(player, DeviceMode) == zox_device_mode_gamepad, "the controllers didn't take the device mode [%i]", zox_getv(player, DeviceMode));
    if (!zox_tst_xr_menu_hands) {
        zox_tst_check(zox_tst_xr_menu_first3, "no 3D button selected");
        zox_tst_check(zox_tst_xr_menu_second && zox_tst_xr_menu_second != zox_tst_xr_menu_first, "the stick didn't move the selection");
        zox_tst_check(zox_tst_xr_menu_toggled, "L3 R3 didn't toggle the navigator off");
    }
    zox_tst_check(zox_tst_xr_menu_pointed, "the right hand's ray didn't select Options");
    zox_tst_check(zox_tst_xr_menu_ray > 0.35f && zox_tst_xr_menu_ray < 1, "the ray's line didn't end on the menu [%.3f]", zox_tst_xr_menu_ray);
    zox_tst_check(zox_tst_xr_menu_clicked, "the trigger (a pinch) didn't click Options");
    zox_tst_check(zox_get_link(world, player, MenuStart) == 0 || !zox_valid(zox_get_link(world, player, MenuStart)), "the start menu stayed open");
}

void zox_tsts_xr_menu(ecs* world) {
    zox_tst_add("xr_menu", zox_tst_xr_menu_ready, zox_tst_xr_menu_check, 90);
    zox_tst_set_setup("xr_menu", zox_tst_xr_sim_setup, 1);
}

void zox_tst_xr_menu_hands_setup() {
    zox_tst_xr_sim_setup();
    zox_tst_xr_menu_hands = 1;
    xr_navigating = 0;
}

void zox_tsts_xr_menu_hands(ecs* world) {
    zox_tst_add("xr_menu_hands", zox_tst_xr_menu_ready, zox_tst_xr_menu_check, 90);
    zox_tst_set_setup("xr_menu_hands", zox_tst_xr_menu_hands_setup, 1);
}

// tst: xr_play, into a game with XR on the simulator, by the controllers alone
//  - A on the start menu, A on the main menu's first button (New Game: tests have no saves), in with the
//      defaults (no realm menu, 3D huds have no text input)
//  - loading: the view dark (load_dark, the camera's CameraLids) with a 3D "Loading" label ahead (a Canvas3), each eye black but for it
//      (tst/xr_load.bmp); gone and lit once playing; the eyes closing and opening over frames, not cut
//  - closing: the lids in from the top and bottom, the world between (tst/xr_lids.bmp)
//  - the eyes don't open before the camera's on the body (it teleports there: a pop)
//  - playing: the game state, the eyes opened (waited for: they open over seconds), the xr camera still the one
//      rendering, both eyes drawing (tst/xr_play.bmp)
//  - run: bash bsh/tst.sh xr_play
int zox_tst_xr_play_stage = 0;
int zox_tst_xr_play_frames = 0;
byte zox_tst_xr_play_playing = 0;
double zox_tst_xr_play_time = 0;        // when playing began
byte zox_tst_xr_play_opened = 0;        // the eyes seen open playing
byte zox_tst_xr_play_load3 = 0;         // the load ui seen, a 3D one, the view dark
byte zox_tst_xr_play_chunks = 0;        // its chunks text counted chunks loaded
int zox_tst_xr_play_load_shot = 0;      // frames fully dark loading, the screenshot asked for at 10
int zox_tst_xr_play_fade_in = 0;        // frames part dark, darkening
int zox_tst_xr_play_fade_out = 0;       // frames part dark, lightening
float zox_tst_xr_play_darkness = 0;
byte zox_tst_xr_play_lids_shot = 0;
int zox_tst_xr_play_opened_early = 0;   // frames the eyes opened with the camera off the body

static inline void zox_tst_xr_play_next() {
    zox_tst_xr_play_stage++;
    zox_tst_xr_play_frames = 0;
}

int zox_tst_xr_realm_scrolls = 0;      // the realm menu's rows past its view (-1 no list)

// a realm menu up (a new realm's: its name and seed, or a loaded one's: its seed), 3D on 3D huds: the stick down to
//  Enter, then A. 1 while it's up (A and the stick scripted), 0 if none
byte zox_tst_xr_realm_enter(ecs* world, entity canvas, int f) {
    entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuNewRealm));
    if (!zox_valid(menu)) {
        menu = zox_get_child_by_id(world, canvas, zox_id(MenuRealm));
    }
    if (!zox_valid(menu)) {
        return 0;
    }
    // all its rows shown, Enter without scrolling (it was clipped on a headset)
    const entity list = zox_get_link(world, zox_get_link(world, menu, ScrollviewLink), ListUILink);
    zox_tst_xr_realm_scrolls = zox_valid(list) ? get_scrollview_max_start(world, list) : -1;
    const entity right = xr_controllers[xr_hand_right];
    const entity target = zox_valid(right) ? zox_getv(right, Target) : 0;
    const byte on_enter = zox_valid(target) && zox_has(target, ClickEvent) &&
        (zox_getv(target, ClickEvent) == &on_confirmed_new_realm ||
        zox_getv(target, ClickEvent) == &button_event_menu_realm_confirm);
    xr_sim_script_stick = on_enter || f % 16 >= 3 ? float2_zero : (float2) { 0, -1 };
    xr_script_buttons[zox_btn_a] = on_enter && f % 30 >= 20 && f % 30 < 24;
    // a shot of it, Enter selected (tst/xr_realm.bmp)
    static byte shot = 0;
    if (on_enter && !shot && !zox_screenshot_request[0]) {
        shot = 1;
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_realm.bmp"));
    }
    return 1;
}

byte zox_tst_xr_play_ready(ecs* world) {
    const entity player = zox_players[0];
    if (!zox_valid(xr_camera) || !zox_valid(player)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity game = zox_get_link(world, player, GameLink);
    zox_tst_xr_play_frames++;
    // A held for a few frames, then let go (a click is its release)
    xr_script_buttons[zox_btn_a] = zox_tst_xr_play_frames >= 20 && zox_tst_xr_play_frames < 24 && zox_tst_xr_play_stage < 2;
    {
        const float darkness = zox_getv(xr_camera, CameraLids);
        if (darkness > 0 && darkness < 1) {
            if (darkness > zox_tst_xr_play_darkness) {
                zox_tst_xr_play_fade_in++;
                if (!zox_tst_xr_play_lids_shot && darkness < 0.3f && !zox_screenshot_request[0]) {
                    zox_tst_xr_play_lids_shot = 1;
                    remove(zox_tst_path("xr_lids.bmp"));
                    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_lids.bmp"));
                }
            } else if (darkness < zox_tst_xr_play_darkness) {
                zox_tst_xr_play_opened_early += !xr_body_head(world, xr_camera);
                zox_tst_xr_play_fade_out++;
            }
        }
        zox_tst_xr_play_darkness = darkness;
    }
    switch (zox_tst_xr_play_stage) {
        case 0:
            zox_tst_waiting = "the start menu";
            if (zox_tst_xr_play_frames >= 30 && !zox_valid(zox_get_link(world, player, MenuStart))) {
                zox_tst_xr_play_next();
            }
            return 0;
        case 1:
            zox_tst_waiting = "the main menu, then new game";
            if (zox_tst_xr_play_frames >= 30 && !zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuMain)))) {
                zox_tst_xr_play_next();
            }
            if (zox_tst_xr_play_frames >= 60) {
                zox_tst_xr_play_frames = 0;     // pressed again, if the selection wasn't there yet
            }
            return 0;
        case 2:
            zox_tst_waiting = "playing";
            // the new realm menu, 3D: Enter
            if (zox_tst_xr_realm_enter(world, canvas, zox_tst_xr_play_frames)) {
                return 0;
            }
            {
                const entity load_ui = zox_get_child_by_id(world, canvas, zox_id(LoadUI));
                if (zox_valid(load_ui)) {
                    zox_tst_xr_play_load3 |= zox_has(load_ui, Canvas3) && load_dark;
                    // its chunks text counting, in 3D as in 2D (tst load_lids)
                    const entity chunks = zox_get_child_by_id(world, load_ui, zox_id(LoadUIChunks));
                    if (zox_valid(chunks) && zox_has(chunks, TextData) && !zox_tst_xr_play_chunks) {
                        char* text = get_zext_text(zox_get(chunks, TextData));
                        uint loaded = 0, total = 0;
                        zox_tst_xr_play_chunks = text && sscanf(text, "Chunks [%u/%u]", &loaded, &total) == 2 &&
                            loaded > 0 && total > 0;
                        free(text);
                    }
                    if (zox_getv(xr_camera, CameraLids) >= 1 && ++zox_tst_xr_play_load_shot == 10) {
                        remove(zox_tst_path("xr_load.bmp"));
                        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_load.bmp"));
                    }
                }
            }
            if (zox_valid(game) && zox_getv(game, GameState) == zox_game_state_playing) {
                zox_tst_xr_play_playing = 1;
                zox_tst_xr_play_time = zox_current_time;
                zox_tst_xr_play_next();
            }
            return 0;
        case 3: {
            // the eyes open over time (load_lids_system: held till on the body, then opened over a second), not
            //  frames: waited for, up to a few seconds (the check fails them still dark)
            const byte dark = load_dark || load_lids || zox_getv(xr_camera, CameraLids) > 0;
            zox_tst_waiting = dark ? "the eyes open playing" : "the world drawn playing (120 frames)";
            if (!dark && !zox_tst_xr_play_opened) {
                zox_tst_xr_play_opened = 1;
                zox_log("[tst] xr_play: the eyes open [%.2fs] after playing", zox_current_time - zox_tst_xr_play_time);
            }
            if (zox_tst_xr_play_frames < 120 || (dark && zox_current_time - zox_tst_xr_play_time < 5)) {
                return 0;
            }
            zox_tst_xr_play_next();
            remove(zox_tst_path("xr_play.bmp"));
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("xr_play.bmp"));
            return 0;
        }
        case 4:
            zox_tst_waiting = "the screenshot";
            return !zox_screenshot_request[0];
    }
    return 0;
}

// an eye's share of black pixels, and of bright ones (the label's)
static inline void zox_tst_xr_dark_eye(const byte* pixels, int2 size, int eye, float* black, float* lit) {
    const int half = size.x / 2;
    int blacks = 0, lits = 0;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            const byte* p = zox_tst_pixel(pixels, size, x + eye * half, y);
            const int sum = p[0] + p[1] + p[2];
            blacks += sum < 12;
            lits += sum > 60;
        }
    }
    *black = blacks / ((float) half * size.y);
    *lit = lits / ((float) half * size.y);
}

void zox_tst_xr_play_check(ecs* world) {
    zox_tst_check(zox_tst_xr_play_playing, "never playing");
    zox_tst_check(zox_tst_xr_realm_scrolls == 0, "the realm menu hid [%i] rows, Enter needed scrolling", zox_tst_xr_realm_scrolls);
    zox_tst_check(zox_tst_xr_play_load3, "loading had no 3D load ui on a dark view");
    zox_tst_check(zox_tst_xr_play_chunks, "the 3D load ui's chunks text never counted chunks loaded");
    zox_tst_check(!load_dark && !load_lids && zox_getv(xr_camera, CameraLids) == 0, "still dark playing [%.2f]", zox_getv(xr_camera, CameraLids));
    zox_log("[tst] xr_play: closed over [%i] frames, opened over [%i], opened off the body [%i]", zox_tst_xr_play_fade_in, zox_tst_xr_play_fade_out, zox_tst_xr_play_opened_early);
    zox_tst_check(zox_tst_xr_play_opened_early == 0, "the eyes opened before the camera was on the body [%i frames]", zox_tst_xr_play_opened_early);
    {
        int2 size;
        byte* pixels = zox_load_bmp(zox_tst_path("xr_lids.bmp"), &size);
        zox_tst_check(pixels != NULL, "no screenshot tst/xr_lids.bmp (the eyes closing)");
        if (pixels) {
            // the left eye: its top and bottom rows black, its middle the world
            const int half = size.x / 2;
            int top_black = 0, bottom_black = 0, middle_lit = 0;
            for (int x = half / 4; x < half * 3 / 4; x++) {
                const byte* t = zox_tst_pixel(pixels, size, x, size.y - 2);
                const byte* b = zox_tst_pixel(pixels, size, x, 1);
                const byte* m = zox_tst_pixel(pixels, size, x, size.y / 2);
                top_black += t[0] + t[1] + t[2] < 12;
                bottom_black += b[0] + b[1] + b[2] < 12;
                middle_lit += m[0] + m[1] + m[2] >= 12;
            }
            const int across = half / 2;
            zox_log("[tst] xr_play: closing, the top row black [%i] the bottom [%i] the middle lit [%i] of [%i]", top_black, bottom_black, middle_lit, across);
            zox_tst_check(top_black > across * 0.9f && bottom_black > across * 0.9f, "closing, no lids at the top and bottom [%i] [%i]", top_black, bottom_black);
            zox_tst_check(middle_lit > across * 0.9f, "closing, the middle's shut already [%i]", middle_lit);
            free(pixels);
        }
    }
    zox_tst_check(zox_tst_xr_play_fade_in >= 3, "loading cut to black, no fade in [%i frames]", zox_tst_xr_play_fade_in);
    zox_tst_check(zox_tst_xr_play_fade_out >= 3, "loading cut from black, no fade out [%i frames]", zox_tst_xr_play_fade_out);
    zox_tst_check(!zox_valid(zox_get_child_by_id(world, zox_get_link(world, zox_players[0], CanvasLink), zox_id(LoadUI))), "the load ui is up playing");
    {
        int2 size;
        byte* pixels = zox_load_bmp(zox_tst_path("xr_load.bmp"), &size);
        zox_tst_check(pixels != NULL, "no screenshot tst/xr_load.bmp");
        if (pixels) {
            for (int i = 0; i < 2; i++) {
                float black, lit;
                zox_tst_xr_dark_eye(pixels, size, i, &black, &lit);
                zox_log("[tst] xr_play: loading, eye [%i] black [%.3f] label [%.4f]", i, black, lit);
                zox_tst_check(black > 0.8f, "loading, eye [%i] isn't dark [%.3f black]", i, black);
                zox_tst_check(lit > 0.002f, "loading, eye [%i] shows no label [%.4f]", i, lit);
            }
            free(pixels);
        }
    }
    zox_tst_check(main_cameras[0] == xr_camera, "the main camera isn't the xr camera");
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("xr_play.bmp"), &size);
    zox_tst_check(pixels != NULL, "no screenshot tst/xr_play.bmp");
    if (!pixels) {
        return;
    }
    const int half = size.x / 2;
    int drawn[2] = { 0, 0 };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < half; x++) {
            for (int i = 0; i < 2; i++) {
                const byte* p = zox_tst_pixel(pixels, size, x + i * half, y);
                drawn[i] += abs(p[0] - xr_clear_color.r) + abs(p[1] - xr_clear_color.g) + abs(p[2] - xr_clear_color.b) > 12;
            }
        }
    }
    const float total = (float) half * size.y;
    zox_log("[tst] [metric] xr_play drawn [%.2f] [%.2f]", drawn[0] / total, drawn[1] / total);
    zox_tst_check(drawn[0] > total * 0.3f && drawn[1] > total * 0.3f, "an eye drew little in game [%.2f] [%.2f]", drawn[0] / total, drawn[1] / total);
    free(pixels);
}

void zox_tsts_xr_play(ecs* world) {
    zox_tst_add("xr_play", zox_tst_xr_play_ready, zox_tst_xr_play_check, 120);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("xr_play");
    zox_tst_set_setup("xr_play", zox_tst_xr_sim_setup, 1);
}
