// 3D huds (zox_huds3D, on while XR is): menus as panels in the world, ahead of the player's camera
//  - before the camera's spawned (huds boot before xr's camera), the main menu camera's spot, where it spawns
#define huds3_distance 1.2f        // metres ahead
#define huds3_label_height 0.06f

void huds3_pose(ecs* world, entity player, float distance, float3* position, float4* rotation) {
    *position = main_menu_camera_position;
    *rotation = main_menu_camera_rotation;
    const entity camera = zox_get_link(world, player, CameraLink);
    if (zox_valid(camera) && zox_has(camera, Position3D) && zox_has(camera, Rotation3D)) {
        *position = zox_getv(camera, Position3D);
        *rotation = zox_getv(camera, Rotation3D);
    }
    *position = move_along_direction(*position, *rotation, -distance);
}

// a 3D hud's root ahead of the player's head, the canvas's child (found and deleted as a 2D one), what's in it spawned
//  by the same code as in 2D (the 3D twins, ui_prefab_for): a canvas3 of size pixels, height metres tall
entity huds3_spawn_root(ecs* world, entity player, entity canvas, int2 size, float height) {
    float3 position;
    float4 rotation;
    huds3_pose(world, player, huds3_distance, &position, &rotation);
    const entity e = spawn_canvas3(world, prefab_canvas3, position, height, size);
    zox_setv(e, Rotation3D, rotation);
    zox_set_parent(world, e, canvas);
    zox_link(world, e, PlayerLink, player);
    zox_setv(e, FollowOffset, ((float3) { 0, 0, -huds3_distance }));
    const entity camera = zox_get_link(world, player, CameraLink);
    if (zox_valid(camera)) {
        zox_link(world, e, FollowTargetLink, camera);
    }
    return e;
}

static inline float3 huds3_anchor_offset(float2 anchor) {
    return (float3) { (anchor.x - 0.5f) * 1.2f, (anchor.y - 0.5f) * 0.8f, 0 };
}

// a window's room at huds3_distance: under the taskbar, over the action bar (0.2m under the head at 0.5m: ~0.44 at 1.2)
#define taskbar3_above 0.36f        // metres above the menus' middle, on 3D huds
#define taskbar3_height 0.09f       // metres high (a window's own height in 3D made it about an eye's width)
#define huds3_window_top (taskbar3_above - taskbar3_height / 2 - 0.02f)
#define huds3_window_bottom -0.42f
#define huds3_window_height_max 0.42f   // a menu's tallest (its width follows), with the width ~38% of an eye's at most
#define huds3_window_width_max 0.48f    // a menu's widest, ~38% of an eye's width at 1.2m (doc/design/ui.md; the options were 61%: very large on the Quest)
#define huds3_window_middle 0.0f       // a menu's middle, level with the eyes (its 2D anchor, 0.7 up the screen, put the options 0.16 above: its top out of view, Quest 2026-12-21)

// a 3D window ahead of its canvas's player (spawn_window on 3D huds: ui_window3_pose); a centred one (the menus')
//  a little under the eyes, no taller than huds3_window_height_max, fitted between the taskbar and the action bar:
//  shrunk to their gap, moved off them (Quest play test: the tab strip over windows' titles)
void huds3_window_pose(ecs* world, entity window, entity canvas, float2 anchor, float* height, float3* position, float4* rotation) {
    const entity player = zox_get_link(world, canvas, PlayerLink);
    huds3_pose(world, player, huds3_distance, position, rotation);
    float3 offset = float3_add(huds3_anchor_offset(anchor), (float3) { 0, 0, -huds3_distance });
    // every window's size capped, the menus' and a dialogue's (anchored high, it kept its 2D size: 69% of the canvas
    //  wide, far past the view, Quest play test 2026-12-21)
    *height = float_min(*height, float_min(huds3_window_height_max, huds3_window_top - huds3_window_bottom));
    const int2 size = zox_has(window, LayoutSize) ? zox_getv(window, LayoutSize) : int2_zero;
    if (size.x > 0 && size.y > 0) {
        *height = float_min(*height, huds3_window_width_max * size.y / size.x);
    }
    // the menus' (any anchor off the edges: the options' 2D one is 0.7 up the screen) placed level with the eyes, between
    //  the huds; a hud at an edge (the taskbar, anchored top) stays there
    if (anchor.y > 0 && anchor.y < 1) {
        offset.y = 0;
        offset.y += huds3_window_middle;
        offset.y = float_max(float_min(offset.y, huds3_window_top - *height / 2), huds3_window_bottom + *height / 2);
    }
    *position = float3_add(*position, float4_rotate_float3(*rotation, offset));
    zox_link(world, window, PlayerLink, player);
    const entity camera = zox_get_link(world, player, CameraLink);
    if (zox_valid(camera)) {
        zox_link(world, window, FollowTargetLink, camera);
    }
    zox_setv(window, FollowOffset, offset);
}

// loading: the eyes close (each player's camera's CameraLids: lids from the top and bottom, in 2D and a headset), the
//  "Loading" label over them (2D, or 3D ahead of the head, following it: huds3_follow_system); they open once loaded
//  and the camera's on the body (load_dark_hold), load_lids_system
//  - the fog fading the world to black didn't blacken a headset's view (play test)
byte load_dark = 0;                     // loading: the eyes closing or shut
byte load_dark_hold = 0;                // kept closed: the camera isn't on the body yet (xr: it teleports there, a pop)
byte load_lids = 0;                     // loading drives the lids (closing, or opening after): sleeping's are its own
float huds3_label_fade = 0;             // the 3D label, 0 unseen to 1 lit, once shut
double load_dark_held = 0;              // opened only after this long unheld: the body settles on its spawn first
#define load_dark_close 0.45f           // seconds to close
#define load_dark_open 0.6f             // seconds to open
#define load_dark_hold_time 0.4f
#define huds3_label_fade_time 0.4f

