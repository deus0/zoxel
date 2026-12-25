// a control pipe (--control <fifo>): a line a frame, read without blocking, played as a player's input
//  - mouse x y (window pixels, top left origin, as a screenshot's) | click x y [right] | down [right] | up [right]
//  - wheel n | key <name> (a press, released 2 frames on) | type <text> | wait <frames> | shot <file.bmp> | target
//  - pad <button> [frames]: a gamepad's button (a b x y select guide start ls rs lb rb up down left right lt rt) held
//    for frames (3), on XR's controllers (xr_script_buttons) | stick left|right x y (held until set again)
//    | head yaw pitch [roll] (degrees: XR's head turned, a headset's in place of its tracking) | head off (tracked)
//    | aim left|right yaw pitch (degrees: a hand pointed, at its side of the head) | aim left|right off
//    | aim left|right ui (at the nearest shown 3D ui, wherever it opened: twice to land it)
//    | hand left|right x y z (metres off the head, its frame: x right, y up, -z ahead; scripted until aim ... off)
//    | mode hands|controllers: virtual hands (a pinch: pad rt/lt, a grasp: pad rb/lb, no sticks or face buttons) or
//      virtual controllers (xr_script_hands) | navigator on|off: the right hand's stick selection (L3 R3 on a headset)
//  - /<command> [args]: a terminal command (its reply too)
//  - replies append to <fifo>.out: each line run ("> line"), a shot once written, the element under the mouse and
//    its layer and parent, the mouse's lock, in XR the right hand's selection and its ray's canvas, then each game
//    ray's block or character (target: each hand's, the head's while it's cast, control_rays.c)
//  - near <block, kind or name> [radius]: the closest blocks or characters (door, bed, villager, slime, quest giver, a
//    name or entity number; town: a town's middle, house: a home's), each's yaw from the body's facing, heading (the
//    head's room: head heading pitch), pitch, distance | goto <the same> [radius]: the character walks itself to the
//    nearest (control_goto.c) | goto off
//  - profile <name>: the profiler started, its raw data into tst/profile/<name>/ | profile end | profile log: its report
//  - its mouse and keyboard are the pipe's from then on (zox_mouse_fake, zox_keyboard_fake)
//  - a dev tool, not a player's: none of these are terminal commands (doc/howto/remote_playtest.md)
zox_tag(ControlPipe);

static struct {
    int fd;
    FILE* out;
    char buffer[1024];
    int length;
    int wait;           // frames until the next line
    int release;        // frames until a click or a key lets go
    entity key;         // the key held
    int pad;            // the pad button held (zox_btn_*), + 1
    entity e;           // its terminal commands' reply (ControlPipe), linked to the player
    char shot[256];     // a screenshot asked for, replied once written
} control_pipe = { .fd = -1 };

static void control_reply(const char* text) {
    if (control_pipe.out) {
        fprintf(control_pipe.out, "%s\n", text);
        fflush(control_pipe.out);
    }
}

// a key by its name: a letter, a digit, f1 to f12, or one of the named
static byte control_key(const char* name) {
    static const char* named[] = { "space", "back_quote", "enter", "escape", "backspace", "tab", "lctrl", "rctrl",
        "lalt", "ralt", "lshift", "rshift", "up", "down", "left", "right" };
    for (byte i = 0; i < sizeof(named) / sizeof(*named); i++) {
        if (!strcmp(name, named[i])) {
            return zox_key_space + i;
        }
    }
    if (name[0] && !name[1] && name[0] >= 'a' && name[0] <= 'z') {
        return zox_key_a + name[0] - 'a';
    }
    if (name[0] && !name[1] && name[0] >= '0' && name[0] <= '9') {
        return zox_key_0 + name[0] - '0';
    }
    const int f = name[0] == 'f' ? atoi(name + 1) : 0;
    return f >= 1 && f <= 12 ? zox_key_F1 + f - 1 : zox_key_none;
}

// a gamepad button's type by its name, -1 if none
static int control_pad_button(const char* name) {
    static const char* names[] = { "a", "b", "x", "y", "select", "guide", "start", "ls", "rs", "lb", "rb", "up", "down",
        "left", "right", "lt", "rt" };
    for (int i = 0; i < (int) (sizeof(names) / sizeof(*names)); i++) {
        if (!strcmp(name, names[i])) {
            return i;
        }
    }
    return -1;
}

// an element pointed at (by the mouse, an XR hand), its name and text, its layer and parent, then what's after
static void control_target_reply(ecs* world, const char* by, entity target, const char* after) {
    char text[320];
    snprintf(text, sizeof(text), "%s none%s", by, after);
    if (zox_valid(target)) {
        const entity label = zox_has(target, TextData) ? target : zox_get_child_by_id(world, target, zox_id(TextData));
        char* words = label ? get_zext_text(zox_get(label, TextData)) : NULL;
        const entity parent = zox_get_parent(world, target);
        snprintf(text, sizeof(text), "%s %s [%s] layer %i in %s%s", by, zox_get_name(target), words ? words : "",
            zox_has(target, Layer) ? zox_getv(target, Layer) : -1, parent ? zox_get_name(parent) : "none", after);
        free(words);
    }
    control_reply(text);
}

// a hand's trigger zevice (LT the left's, RT the right's), 0 if none
static entity control_xr_trigger(ecs* world, entity hand, byte type) {
    iter it = zox_children(world, hand);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], ZeviceButton) && zox_getv(it.entities[i], DeviceButtonType) == type) {
                return it.entities[i];
            }
        }
    }
    return 0;
}

// in XR each hand's voxel ray (its result, distance) and its trigger: the runtime's (held), its zevice's (value, disabled),
//  its device's disabled; its character's triggers (A RT's, B LT's) and reach: why a trigger did nothing on a headset
static void control_xr_rays(ecs* world, entity player) {
    const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
    const xr_runtime* runtime = xr_runtime_get();
    char text[400];
    int length = snprintf(text, sizeof(text), "xr rays:");
    for (byte i = 0; i < 2; i++) {
        const entity hand = xr_controllers[i];
        if (!zox_valid(hand)) {
            continue;
        }
        const byte type = i == xr_hand_left ? zox_btn_lt : zox_btn_rt;
        const entity trigger = control_xr_trigger(world, hand, type);
        const RaycastVoxelData* ray = zox_get(hand, RaycastVoxelData);
        length += snprintf(text + length, sizeof(text) - length, " %s ray %i at %.2f, %s held %i zevice %i disabled %i device disabled %i%s;",
            i == xr_hand_left ? "left" : "right", ray->result, ray->distance, i == xr_hand_left ? "LT" : "RT",
            runtime ? runtime->button(world, i, type) : -1, trigger ? zox_getv(trigger, ZeviceButton) : -1,
            trigger ? zox_has(trigger, Disabled) : -1, zox_has(hand, Disabled),
            zox_has(hand, TriggerActionB) ? (zox_getv(hand, TriggerActionB) ? " B on" : " B off") : "");
    }
    if (zox_valid(character)) {
        snprintf(text + length, sizeof(text) - length, " character A %i B %i reach %.2f handed %i", zox_getv(character, TriggerActionA),
            zox_has(character, TriggerActionB) ? zox_getv(character, TriggerActionB) : 0, raycast_range_of(world, character), zox_has(character, RaycastHanded));
    }
    control_reply(text);
}

// a turn's forward (-z) and up (+y) in the world, as text
static int control_turn_text(char* text, int size, const char* name, float4 rotation) {
    const float3 f = float4_rotate_float3(rotation, (float3) { 0, 0, -1 });
    const float3 u = float4_rotate_float3(rotation, float3_up);
    return snprintf(text, size, " %s forward [%.2f %.2f %.2f] up [%.2f %.2f %.2f]", name, f.x, f.y, f.z, u.x, u.y, u.z);
}

// in XR each hand's grip and aim (position, forward, up: the world's) and its body's hand: its bone's turn, its fingers'
//  way and palm's facing as built (xr_hand_axes), and its ghost's turn; to see a hand turned off its controller
static void control_xr_hands(ecs* world) {
    for (byte i = 0; i < 2; i++) {
        char text[700];
        int n = snprintf(text, sizeof(text), "hands %s:", i == xr_hand_left ? "left" : "right");
        float3 position;
        float4 rotation;
        if (xr_hands_grip_world(world, i, &position, &rotation)) {
            n += snprintf(text + n, sizeof(text) - n, " grip at [%.2f %.2f %.2f]", position.x, position.y, position.z);
            n += control_turn_text(text + n, sizeof(text) - n, "grip", rotation);
        }
        const entity device = xr_controllers[i];
        if (zox_valid(device)) {
            position = zox_getv(device, Position3D);
            n += snprintf(text + n, sizeof(text) - n, "; aim at [%.2f %.2f %.2f]", position.x, position.y, position.z);
            n += control_turn_text(text + n, sizeof(text) - n, "aim", zox_getv(device, Rotation3D));
        }
        const entity bone = xr_hands_bone(world, i);
        float3 fingers, palm;
        if (bone) {
            n += control_turn_text(text + n, sizeof(text) - n, "; hand bone", zox_getv(bone, Rotation3D));
        }
        if (bone && xr_hand_axes(world, bone, i == xr_hand_right, &fingers, &palm)) {
            n += snprintf(text + n, sizeof(text) - n, " fingers [%.2f %.2f %.2f] palm [%.2f %.2f %.2f]",
                fingers.x, fingers.y, fingers.z, palm.x, palm.y, palm.z);
        }
        const entity ghost = xr_ghosts[i][0];
        if (zox_valid(ghost)) {
            n += control_turn_text(text + n, sizeof(text) - n, "; ghost", zox_getv(ghost, Rotation3D));
            snprintf(text + n, sizeof(text) - n, " shown %i", !zox_has(ghost, Invisible));
        }
        control_reply(text);
    }
}

// aim <side> ui: a scripted hand turned at the middle of the nearest shown 3D ui (a canvas3), wherever the head faced
//  when it opened (a headset on a desk: the start label off to its side); its turn off its last aim's, so a second
//  call lands it
static void control_aim_ui(ecs* world, byte hand) {
    const entity device = xr_controllers[hand];
    if (!zox_valid(device)) {
        control_reply("aim ui: no controller");
        return;
    }
    const float3 origin = zox_getv(device, Position3D);
    entity closest = 0;
    float nearest = 0;
    float3 target = float3_zero;
    iter it = zox_each_id(world, zox_id(Canvas3));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_is_prefab(e) || !zox_has(e, TransformMatrix) || (zox_has(e, Invisible))) {
                continue;
            }
            const float3 middle = float4_xyz(zox_getv(e, TransformMatrix).w);
            const float distance = float3_distance(origin, middle);
            if (!closest || distance < nearest) {
                closest = e;
                nearest = distance;
                target = middle;
            }
        }
    }
    if (!closest) {
        control_reply("aim ui: no 3D ui shown");
        return;
    }
    const float4 turn = quaternion_from_euler(xr_script_point_euler[hand]);
    const float4 world_turn = zox_getv(device, Rotation3D);
    const float3 way = float4_rotate_float3(quaternion_rotate(turn, quaternion_inverse(world_turn)), float3_sub(target, origin));
    xr_script_point_on[hand] = 1;
    xr_script_point_euler[hand] = (float3) { atan2f(way.y, sqrtf(way.x * way.x + way.z * way.z)), atan2f(-way.x, -way.z), 0 };
    char text[160];
    snprintf(text, sizeof(text), "aim ui: %s at %.2fm", zox_get_name(closest), nearest);
    control_reply(text);
}

// the element under the player's mouse, and in XR what the right hand's ray selected, its canvas, the navigator on or off
static void control_target(ecs* world, entity player) {
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    const entity pointer = mouse ? zox_get_child_by_id(world, mouse, zox_id(ZevicePointer)) : 0;
    char after[96];
    snprintf(after, sizeof(after), ", mouse lock %i", mouse ? zox_getv(mouse, MouseLock) : -1);
    control_target_reply(world, "target", pointer && zox_has(pointer, Target) ? zox_getv(pointer, Target) : 0, after);
    const entity hand = xr_controllers[xr_hand_right];
    if (zox_valid(hand)) {
        const entity ray = zox_get_child_by_id(world, hand, zox_id(ZevicePointer));
        const entity canvas = ray ? zox_get_link(world, ray, CanvasLink) : 0;
        snprintf(after, sizeof(after), ", ray on %s, navigator %s", zox_valid(canvas) ? zox_get_name(canvas) : "nothing", xr_navigating ? "on" : "off");
        control_target_reply(world, "xr target", ray ? zox_getv(ray, Target) : 0, after);
        control_xr_rays(world, player);
    }
    char rays[600] = "";
    control_rays_reply(world, player, rays, sizeof(rays));
    control_reply(rays);
}

// "setting <name> <value>": an app setting by its name (a toggle 0 or 1, a slider's step), as the options set it
static void control_setting(ecs* world, char* rest) {
    char* space = strrchr(rest, ' ');
    if (!space) {
        control_reply("setting <name> <value>");
        return;
    }
    *space = 0;
    control_reply(set_app_setting_byte(world, main_app, rest, (byte) atoi(space + 1)) ? "set" : "no such setting");
}

static void control_run(ecs* world, entity e, char* line) {
    char reply[1100];
    snprintf(reply, sizeof(reply), "> %s", line);
    control_reply(reply);
    const entity player = zox_players[0];
    const int2 window = zox_valid(main_app) && zox_has(main_app, WindowSize) ? zox_getv(main_app, WindowSize) : int2_zero;
    char verb[16] = "", rest[256] = "";
    sscanf(line, "%15s %255[^\n]", verb, rest);
    int x = 0, y = 0;
    const byte at = sscanf(rest, "%i %i", &x, &y) == 2;
    const byte right = strstr(rest, "right") != NULL;
    if (line[0] == '/') {
        char* argument;
        const char* error;
        const entity arg = terminal_command(world, main_app, line, &argument, &error);
        if (arg) {
            invoke_arg(world, arg, e, argument);
        } else {
            control_reply(error);
        }
        return;
    }
    zox_mouse_fake = 1;
    if (at && (!strcmp(verb, "mouse") || !strcmp(verb, "click"))) {
        zox_mouse_fake_position = (int2) { x, window.y - y };     // pointer space: bottom left origin
    }
    if (!strcmp(verb, "click")) {
        *(right ? &zox_mouse_fake_right : &zox_mouse_fake_left) = 1;
        control_pipe.release = 3;
    } else if (!strcmp(verb, "down") || !strcmp(verb, "up")) {
        *(right ? &zox_mouse_fake_right : &zox_mouse_fake_left) = verb[0] == 'd';
    } else if (!strcmp(verb, "wheel")) {
        zox_mouse_fake_wheel = (int2) { 0, atoi(rest) };
        control_pipe.release = 1;
    } else if (!strcmp(verb, "key")) {
        const entity keyboard = zox_get_child_by_id(world, player, zox_id(Keyboard));
        const byte code = control_key(rest);
        control_pipe.key = keyboard && code ? keyboard_get_key(world, keyboard, code) : 0;
        if (control_pipe.key) {
            keyboard_set_key(world, control_pipe.key, 1);
            control_pipe.release = 2;
        } else {
            control_reply("unknown key");
        }
    } else if (!strcmp(verb, "pad")) {
        char name[16] = "";
        int frames = 3;
        sscanf(rest, "%15s %i", name, &frames);
        const int button = control_pad_button(name);
        if (button >= 0 && button <= zox_btn_rt) {
            xr_script_buttons[button] = 1;
            control_pipe.pad = button + 1;
            control_pipe.release = frames > 0 ? frames : 3;
        } else {
            control_reply("unknown pad button");
        }
    } else if (!strcmp(verb, "stick")) {
        float sx = 0, sy = 0;
        char side[8] = "";
        if (sscanf(rest, "%7s %f %f", side, &sx, &sy) == 3) {
            *(!strcmp(side, "left") ? &xr_sim_script_left_stick : &xr_sim_script_stick) = (float2) { sx, sy };
        } else {
            control_reply("stick left|right x y");
        }
    } else if (!strcmp(verb, "aim")) {
        char side[8] = "", off[8] = "";
        float yaw = 0, pitch = 0;
        const byte hand = strncmp(rest, "left", 4) ? 1 : 0;
        if (sscanf(rest, "%7s %7s", side, off) == 2 && !strcmp(off, "off")) {
            xr_script_point_on[hand] = 0;
        } else if (sscanf(rest, "%7s %7s", side, off) == 2 && !strcmp(off, "ui")) {
            control_aim_ui(world, hand);
        } else if (sscanf(rest, "%7s %f %f", side, &yaw, &pitch) == 3) {
            xr_script_point_on[hand] = 1;
            xr_script_point_euler[hand] = float3_scale((float3) { pitch, yaw, 0 }, (float) M_PI / 180);
        } else {
            control_reply("aim left|right yaw pitch | aim left|right off | aim left|right ui");
        }
    } else if (!strcmp(verb, "hand")) {
        char side[8] = "";
        float3 place;
        const byte hand = strncmp(rest, "left", 4) ? 1 : 0;
        if (sscanf(rest, "%7s %f %f %f", side, &place.x, &place.y, &place.z) == 4) {
            xr_script_point_on[hand] = 1;
            xr_script_point_place[hand] = place;
        } else {
            control_reply("hand left|right x y z");
        }
    } else if (!strcmp(verb, "fingers")) {
        char side[8] = "", off[8] = "";
        const byte hand = strncmp(rest, "left", 4) ? 1 : 0;
        float* f = xr_script_fingers[hand];
        if (sscanf(rest, "%7s %7s", side, off) == 2 && !strcmp(off, "off")) {
            xr_script_fingers_on[hand] = 0;
        } else if (sscanf(rest, "%7s %f %f %f %f %f", side, &f[0], &f[1], &f[2], &f[3], &f[4]) == 6) {
            xr_script_fingers_on[hand] = 1;
        } else {
            control_reply("fingers left|right thumb index middle ring pinky | fingers left|right off");
        }
    } else if (!strcmp(verb, "options")) {
        button_event_menu_options(world, (ClickEventData) { .clicker = player });    // as the main menu's Options button
    } else if (!strcmp(verb, "cubes")) {
        zox_dbg_spawn_cubes_up_down(world, zox_players[0]);     // red above, blue below: the view's way up
    } else if (!strcmp(verb, "head")) {
        float yaw = 0, pitch = 0, roll = 0;
        if (!strcmp(rest, "off")) {
            xr_script_head_on = 0;
            xr_script_head_euler = float3_zero;
        } else if (sscanf(rest, "%f %f %f", &yaw, &pitch, &roll) >= 2) {
            xr_script_head_on = 1;
            xr_script_head_euler = float3_scale((float3) { pitch, yaw, roll }, (float) M_PI / 180);
        } else {
            control_reply("head yaw pitch [roll]");
        }
    } else if (!strcmp(verb, "profile")) {
        // profile <name>: the profiler started, its raw data streamed to tst/profile/<name>/ (profile/fun/export.c);
        //  profile end: stopped, its files closed (bsh/tools/profile_summary.sh sums them up); profile log: its report
        if (!strcmp(rest, "log")) {
            zox_tst_profile_log(world, "quest");
        } else if (!strncmp(rest, "match ", 6)) {
            zox_tst_profile_log_matching(world, "quest", rest + 6);
        } else if (!strcmp(rest, "end")) {
            zox_profile_export_end(world);
        } else {
            zox_profile_spikes = 1;
            zox_profile_spike_ms = 100000;
            zox_set_enabled(zox_tst_system, 1);
            zox_set_enabled(zox_profile_frame_begin_system, 1);
            char file[96];
            snprintf(file, sizeof(file), "profile/%s/frames.csv", rest[0] ? rest : "run");
            char folder[512];
            snprintf(folder, sizeof(folder), "%s", zox_tst_path(file));     // its folders made
            *strrchr(folder, '/') = 0;
            zox_profile_export_begin(folder);
        }
    } else if (!strcmp(verb, "hands")) {
        control_xr_hands(world);
    } else if (!strcmp(verb, "mode")) {
        xr_script_hands = !strcmp(rest, "hands");
    } else if (!strcmp(verb, "views")) {
        xr_views_per_eye = !strcmp(rest, "eyes");  // eyes: each eye drawn alone, else both in one pass (multiview)
    } else if (!strcmp(verb, "time")) {
        updating_time = strcmp(rest, "off") != 0;  // off: the world held still, for like with like shots
    } else if (!strcmp(verb, "navigator")) {
        xr_navigator_set(world, !strcmp(rest, "on"));
    } else if (!strcmp(verb, "type")) {
        add_text_typed(rest);
    } else if (!strcmp(verb, "wait")) {
        control_pipe.wait = atoi(rest);
    } else if (!strcmp(verb, "shot") && rest[0]) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", rest);
        snprintf(control_pipe.shot, sizeof(control_pipe.shot), "%s", rest);
    } else if (!strcmp(verb, "target")) {
        control_target(world, player);
    } else if (!strcmp(verb, "near")) {
        char found[1100] = "";
        control_near(world, player, rest, found, sizeof(found));
        control_reply(found);
    } else if (!strcmp(verb, "goto")) {
        char said[200] = "";
        control_goto(world, player, rest, said, sizeof(said));
        control_reply(said);
    } else if (!strcmp(verb, "setting")) {
        control_setting(world, rest);
    } else if (strcmp(verb, "mouse")) {
        control_reply("unknown");
    }
}

// a line a frame, once the last's click or key let go and its wait is done; at the frame's end, as a test's input (its
//  presses seen by every system the next frame, immediate)
static void control_pipe_step(ecs* world) {
    const entity e = control_pipe.e;
    if (!zox_valid(e)) {
        return;
    }
    // its player, once there: terminal commands act on it
    if (zox_valid(zox_players[0]) && zox_get_link(world, e, PlayerLink) != zox_players[0]) {
        zox_link(world, e, PlayerLink, zox_players[0]);
    }
    const char* went = control_goto_step(world, zox_players[0]);
    if (went) {
        control_reply(went);
    }
    if (control_pipe.release && !--control_pipe.release) {
        zox_mouse_fake_left = zox_mouse_fake_right = 0;
        zox_mouse_fake_wheel = int2_zero;
        if (control_pipe.key) {
            keyboard_set_key(world, control_pipe.key, 0);
            control_pipe.key = 0;
        }
        if (control_pipe.pad) {
            xr_script_buttons[control_pipe.pad - 1] = 0;
            control_pipe.pad = 0;
        }
    }
    if (control_pipe.shot[0] && !zox_screenshot_request[0]) {
        char reply[300];
        snprintf(reply, sizeof(reply), "shot %s", control_pipe.shot);
        control_reply(reply);
        control_pipe.shot[0] = 0;
    }
    if (control_pipe.release || control_pipe.shot[0] || (control_pipe.wait && control_pipe.wait--)) {
        return;
    }
    const int room = (int) sizeof(control_pipe.buffer) - 1 - control_pipe.length;
    const int got = room > 0 ? (int) read(control_pipe.fd, control_pipe.buffer + control_pipe.length, room) : 0;
    control_pipe.length += got > 0 ? got : 0;
    control_pipe.buffer[control_pipe.length] = 0;
    char* end = strchr(control_pipe.buffer, '\n');
    if (!end) {
        control_pipe.length = room > 0 ? control_pipe.length : 0;   // a line too long: dropped
        return;
    }
    *end = 0;
    char line[1024];
    snprintf(line, sizeof(line), "%s", control_pipe.buffer);
    control_pipe.length -= end + 1 - control_pipe.buffer;
    memmove(control_pipe.buffer, end + 1, control_pipe.length + 1);
    if (line[0]) {
        control_run(world, e, line);
    }
}

void control_pipe_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    control_pipe_step(world);
    zox_sys_on_end();
} zoxd_system(control_pipe_system);

// a terminal command's reply to the pipe
static void control_pipe_result_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity reply = zox_get_link(world, request, ArgReplyLink);
        if (reply && zox_has(reply, ControlPipe)) {
            control_reply(zox_get(request, ArgResult)->value);
            zox_delete(request);
        }
    }
}

// --control <fifo>: made if missing, opened to read without blocking (and to write, so it never ends when a writer's
//  echo closes it), replies to <fifo>.out
void control_pipe_open(ecs* world, const char* path) {
#ifdef zox_windows
    zox_loge("[control] no fifos on windows");
    return;
#else
    mkfifo(path, 0600);
    control_pipe.fd = open(path, O_RDWR | O_NONBLOCK);
#endif
    char out[512];
    snprintf(out, sizeof(out), "%s.out", path);
    control_pipe.out = fopen(out, "a");
    if (control_pipe.fd < 0 || !control_pipe.out) {
        zox_loge("[control] cannot open [%s]", path);
        return;
    }
    zox_keyboard_fake = 1;
    zox_enable(zox_id(control_pipe_system));   // registered off at import: not in an observer (a staged world)
    control_pipe.e = zox_new();
    zox_add(control_pipe.e, ControlPipe);
    zox_log("+ [control] reading [%s], replies [%s]", path, out);
    control_reply("ready");
}

static void register_control_pipe(ecs* world) {
    zoxd_tag(ControlPipe);
    // off until a pipe opens: an immediate system is a merge a frame (tst pipeline_syncs)
    zox_system_immediate(control_pipe_system, zoxp_dbg_end, 0);
    zox_disable(zox_id(control_pipe_system));
    zox_on_add(control_pipe_result_event, [none] args.ArgResultReady);
}
