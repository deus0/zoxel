// tst: xr_icons, the game menus' icons drawn in the eyes (the headset showed blank ones): in play on the huds fixture,
//  the hands' pointers on (VR's default), Y opens the game menus, then the Status window
//  - every taskbar icon and every Status icon on the gpu (a texture, a mesh uploaded)
//  - their pixels in the left eye: a shot (tst/xr/xr_icons/xr_eyes/icons.bmp), then one with the icons hidden
//    (icons_hidden.bmp); each icon's rect in it, from its corners through the eye's own view and projection, has to
//    change between them (an icon drawn blank, its texture empty or culled, changes nothing)
//  - the taskbar with the pointers has the action bar's tab too (doc/design/ui.md): lit while the bar is shown, its
//    window the bar itself (the 7th tab in the menus' order: it opens no window of its own)
//  - run: bash bsh/tst.sh xr_icons
#define zox_tst_xr_icons_max 64
#define zox_tst_xr_icons_changed 8      // an icon's rect, its mean change between the shots (of 255, a channel): a dark one ~19, none ~0
int zox_tst_xr_icons_stage = 0;
int zox_tst_xr_icons_frames = 0;
int zox_tst_xr_icons_still = 0;         // frames the icons haven't moved
float3 zox_tst_xr_icons_sum;            // their positions summed, to see them settled
entity zox_tst_xr_icons[zox_tst_xr_icons_max];
int zox_tst_xr_icons_count = 0;
int zox_tst_xr_icons_drawn = 0;         // icons whose rect changed between the shots
int zox_tst_xr_icons_frames_count = 0;  // the taskbar's frames
int zox_tst_xr_icons_actions_lit = -1;  // the action bar's frame lit, -1 none found
int zox_tst_xr_icons_status = 0;        // the Status window's icons

extern char zox_screenshot_request[256];

static inline void zox_tst_xr_icons_path(char* path, int size, const char* name) {
    char file[64];
    snprintf(file, sizeof(file), "xr_eyes/%s.bmp", name);
    snprintf(path, size, "%s", zox_tst_path(file));
}

// the icons under e (a window), into zox_tst_xr_icons
static void zox_tst_xr_icons_collect(ecs* world, entity e) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            if (zox_has(child, Icon) && zox_has(child, Element3) && zox_tst_xr_icons_count < zox_tst_xr_icons_max) {
                zox_tst_xr_icons[zox_tst_xr_icons_count++] = child;
            }
            zox_tst_xr_icons_collect(world, child);
        }
    }
}

// on the gpu, to be drawn: its texture and its mesh uploaded
static inline byte zox_tst_xr_icon_ready(ecs* world, entity e) {
    return zox_has(e, TextureGPULink) && zox_getv(e, TextureGPULink) && zox_has(e, MeshRenderCount) &&
        zox_getv(e, MeshRenderCount);
}

// the game menus' icons: the taskbar's and the Status window's, 0 till they're all up and settled
static byte zox_tst_xr_icons_gather(ecs* world, entity canvas) {
    zox_tst_xr_icons_count = 0;
    const entity taskbar = zox_get_child_by_id(world, canvas, zox_id(Taskbar));
    const entity status = zox_get_child_by_id(world, canvas, zox_id(MenuStats));
    if (!zox_valid(taskbar) || !zox_valid(status)) {
        return 0;
    }
    zox_tst_xr_icons_collect(world, taskbar);
    const int taskbar_icons = zox_tst_xr_icons_count;
    zox_tst_xr_icons_collect(world, status);
    zox_tst_xr_icons_status = zox_tst_xr_icons_count - taskbar_icons;
    if (!taskbar_icons || !zox_tst_xr_icons_status) {
        return 0;
    }
    float3 sum = float3_zero;
    for (int i = 0; i < zox_tst_xr_icons_count; i++) {
        if (!zox_tst_xr_icon_ready(world, zox_tst_xr_icons[i])) {
            return 0;
        }
        sum = float3_add(sum, float4x4_get_position(zox_getv(zox_tst_xr_icons[i], TransformMatrix)));
    }
    // settled: the windows eased into place, their icons still
    zox_tst_xr_icons_still = float3_distance(sum, zox_tst_xr_icons_sum) < 0.0001f ? zox_tst_xr_icons_still + 1 : 0;
    zox_tst_xr_icons_sum = sum;
    return zox_tst_xr_icons_still >= 10;
}

static void zox_tst_xr_icons_hide(ecs* world, byte hidden) {
    for (int i = 0; i < zox_tst_xr_icons_count; i++) {
        zox_setv(zox_tst_xr_icons[i], Invisible, hidden);
    }
}

// an icon's rect in the left eye (pixels from its bottom left: x0, x1, y0, y1), through the eye's view and projection
static int4 zox_tst_xr_icon_rect(ecs* world, entity e, int2 eye) {
    const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas3));
    const float metres = zox_getv(canvas, Scale1) / zox_getv(canvas, LayoutSize).y;
    const float2 half = float2_multiply_float(int2_to_float2(zox_getv(e, LayoutSize)), metres * 0.5f);
    const float4 rotation = zox_getv(canvas, Rotation3D);
    const float3 right = float3_scale(float4_rotate_float3(rotation, float3_right), half.x);
    const float3 up = float3_scale(float4_rotate_float3(rotation, float3_up), half.y);
    const float3 centre = float4x4_get_position(zox_getv(e, TransformMatrix));
    const float4x4 view = xr_eye_view_projection(xr_sim_eye_matrix(0, xr_sim_head_rotation()),
        xr_sim_eye_fov(0, eye.x / (float) eye.y), xr_view_body_get(), 0);
    float2 low = { 1e9f, 1e9f }, high = { -1e9f, -1e9f };
    for (byte c = 0; c < 4; c++) {
        const float3 corner = float3_add(centre, float3_add(float3_scale(right, c & 1 ? 1 : -1), float3_scale(up, c & 2 ? 1 : -1)));
        const float4 clip = float4x4_multiply_float4(view, float4_from_float3(corner, 1));
        const float2 at = { (clip.x / clip.w * 0.5f + 0.5f) * eye.x, (clip.y / clip.w * 0.5f + 0.5f) * eye.y };
        low = (float2) { fminf(low.x, at.x), fminf(low.y, at.y) };
        high = (float2) { fmaxf(high.x, at.x), fmaxf(high.y, at.y) };
    }
    // its inner part: the rect's edge blends with the frame round it
    const float2 inset = float2_multiply_float(float2_sub(high, low), 0.15f);
    return (int4) { (int) ceilf(low.x + inset.x), (int) (high.x - inset.x), (int) ceilf(low.y + inset.y), (int) (high.y - inset.y) };
}

// the icons whose rect changed between the shots (drawn, then hidden)
static void zox_tst_xr_icons_measure(ecs* world) {
    char shown_path[256], hidden_path[256];
    zox_tst_xr_icons_path(shown_path, sizeof(shown_path), "icons");
    zox_tst_xr_icons_path(hidden_path, sizeof(hidden_path), "icons_hidden");
    int2 size, size2;
    byte* shown = zox_load_bmp(shown_path, &size);
    byte* hidden = zox_load_bmp(hidden_path, &size2);
    if (shown && hidden && int2_equals(size, size2)) {
        const int2 eye = { size.x / 2, size.y };
        // its rows top first; vulkan's eyes are drawn top down as a headset's (runtime.c xr_direct_flip_y), the
        //  simulator's window shows them so
        const byte top_down = render_backend == zox_render_backend_vulkan;
        for (int i = 0; i < zox_tst_xr_icons_count; i++) {
            const int4 r = zox_tst_xr_icon_rect(world, zox_tst_xr_icons[i], eye);
            double change = 0;
            int pixels = 0;
            for (int y = int_max(0, r.z); y <= int_min(eye.y - 1, r.w); y++) {
                const int row = top_down ? y : eye.y - 1 - y;
                for (int x = int_max(0, r.x); x <= int_min(eye.x - 1, r.y); x++) {
                    const byte* a = zox_tst_pixel(shown, size, x, row);
                    const byte* b = zox_tst_pixel(hidden, size, x, row);
                    change += (abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2])) / 3.0;
                    pixels++;
                }
            }
            change = pixels ? change / pixels : 0;
            zox_tst_xr_icons_drawn += pixels > 0 && change > zox_tst_xr_icons_changed;
            zox_log("[tst] xr_icons: [%s] rect [%i %i %i %i], its pixels changed [%.1f]",
                zox_get_name(zox_get_parent(world, zox_tst_xr_icons[i])), r.x, r.y, r.z, r.w, change);
        }
    }
    free(shown);
    free(hidden);
}

byte zox_tst_xr_icons_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const int f = ++zox_tst_xr_icons_frames;
    zox_tst_progress(zox_tst_xr_icons_stage * 1000 + f);
    xr_script_buttons[zox_btn_y] = zox_tst_xr_icons_stage == 0 && f >= 10 && f < 14;
    if (zox_screenshot_request[0]) {
        return 0;
    }
    entity frames[navigator_frames_max];
    const int count = navigator_frames(world, canvas, frames);
    switch (zox_tst_xr_icons_stage) {
        case 0:
            zox_tst_waiting = "Y, the game menus up";
            if (f == 1) {
                xr_navigator_set(world, 0);     // the hands' pointers, VR's default (doc/design/vr.md Inputs)
            }
            if (zox_getv(player, PlayerState) != zox_player_state_paused || !count) {
                return 0;
            }
            zox_tst_xr_icons_frames_count = count;
            for (int i = 0; i < count; i++) {
                const entity id = zox_getv(frames[i], TaskbarWindowID);
                zox_log("[tst] xr_icons: tab [%i] [%s] lit [%i]", (int) zox_getv(frames[i], ChildIndex) + 1,
                    zox_get_name(id), zox_getv(frames[i], ActiveState));
                if (id == zox_id(MenuActions)) {
                    zox_tst_xr_icons_actions_lit = zox_getv(frames[i], ActiveState) != 0;
                }
            }
            zox_tst_xr_icons_stage = 1;
            zox_tst_xr_icons_frames = 0;
            return 0;
        case 1:
            zox_tst_waiting = "the taskbar's and Status' icons on the gpu, settled";
            // Status opened by its tab once the menus' first window is up (again if that closed it)
            if (f % 30 == 0 && !zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuStats)))) {
                for (int i = 0; i < count; i++) {
                    if (zox_getv(frames[i], TaskbarWindowID) == zox_id(MenuStats) && !zox_getv(frames[i], ActiveState)) {
                        taskbar_frame_toggle(world, frames[i], player);
                    }
                }
            }
            if (!zox_tst_xr_icons_gather(world, canvas)) {
                return 0;
            }
            zox_tst_xr_eyes_screenshot("icons");
            zox_tst_xr_icons_stage = 2;
            zox_tst_xr_icons_frames = 0;
            return 0;
        case 2:
            zox_tst_waiting = "the icons hidden, a shot";
            if (f == 1) {
                zox_tst_xr_icons_hide(world, 1);
            } else if (f == 4) {
                zox_tst_xr_eyes_screenshot("icons_hidden");
                zox_tst_xr_icons_stage = 3;
            }
            return 0;
        case 3:
            zox_tst_xr_icons_hide(world, 0);
            zox_tst_xr_icons_measure(world);
            return 1;
    }
    return 0;
}

void zox_tst_xr_icons_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_icons_count > zox_tst_xr_icons_status && zox_tst_xr_icons_status > 0,
        "[%i] icons, [%i] of them Status'", zox_tst_xr_icons_count, zox_tst_xr_icons_status);
    zox_tst_check(zox_tst_xr_icons_drawn == zox_tst_xr_icons_count, "[%i] of [%i] icons drawn in the eye",
        zox_tst_xr_icons_drawn, zox_tst_xr_icons_count);
    zox_tst_check(zox_tst_xr_icons_actions_lit == 1, "the action bar's tab of [%i] not lit with the bar shown [%i]",
        zox_tst_xr_icons_frames_count, zox_tst_xr_icons_actions_lit);
}

// the eyes big enough to see an icon's pixels (a taskbar icon ~10 across)
void zox_tst_xr_icons_setup() {
    zox_tst_xr_stick_setup();
    window_size_override = (int2) { 1440, 720 };
}

void zox_tsts_xr_icons(ecs* world) {
    zox_tst_add("xr_icons", zox_tst_xr_icons_ready, zox_tst_xr_icons_check, 120);
    zox_tst_set_setup("xr_icons", zox_tst_xr_icons_setup, 1);
}
