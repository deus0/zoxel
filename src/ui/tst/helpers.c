// Helpers for ui tests (used by huds/tst and later ui tests)
//  - find a button by its click event, and click it directly (tests what the button does)
//  - or click it with the fake mouse (tests the whole path: mouse > raycast > click event)
//      - the fake mouse replaces the os mouse while set, see zox_mouse_fake in inputs/set

// finds e, or a descendant of e, with a ClickEvent of on_click
entity zox_tst_find_click(
    ecs* world,
    entity e,
    void (*on_click)(ecs*, ClickEventData))
{
    if (zox_has(e, ClickEvent) && zox_getv(e, ClickEvent) == on_click) {
        return e;
    }
    iter it2 = zox_children(world, e);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity found = zox_tst_find_click(world, it2.entities[j], on_click);
            if (found) {
                zox_children_end(it2);
                return found;
            }
        }
    }
    return 0;
}

// calls a button's click event, as if player clicked it
static inline void zox_tst_click(
    ecs* world,
    entity player,
    entity button)
{
    void (*on_click)(ecs*, ClickEventData) = zox_getv(button, ClickEvent);
    // deferred, as click_event_system calls it inside a system: what it spawns isn't set until the frame's merge
    //  (called straight, the options menu read its new window's sizes fine; clicked, they weren't there: it crashed)
    zox_defer_begin();
    on_click(world, (ClickEventData) { .clicker = player, .clicked = button });
    zox_defer_end();
}

// counts every descendant of e (not e itself)
int zox_tst_count_descendants(
    ecs* world,
    entity e)
{
    int count = 0;
    iter it2 = zox_children(world, e);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            count += 1 + zox_tst_count_descendants(world, it2.entities[j]);
        }
    }
    return count;
}

// is e the ancestor, or one of its descendants
byte zox_tst_is_within(
    ecs* world,
    entity e,
    entity ancestor)
{
    for (int depth = 0; zox_valid(e) && depth < 64; depth++) {
        if (e == ancestor) {
            return 1;
        }
        e = zox_get_parent(world, e);
    }
    return 0;
}

// a ui element's centre in pointer space (bottom left origin), as element_raycast_system sees it
//  - returns 0 if the element or the canvas's camera isn't ready
byte zox_tst_ui_pointer_position(
    ecs* world,
    entity canvas,
    entity e,
    int2* position)
{
    CanvasViewport viewport;
    if (!get_canvas_viewport(world, canvas, &viewport) ||
        !zox_has(e, Position2) ||
        !zox_has(e, LayoutSize))
    {
        return 0;
    }
    const int4 bounds = get_element_pointer_bounds(
        world,
        &viewport,
        e,
        zox_getv(e, Position2),
        zox_getv(e, LayoutSize));
    *position = (int2) {
        (bounds.x + bounds.y) / 2,
        (bounds.z + bounds.w) / 2
    };
    return 1;
}

// an element laid out and holding still, for a test to wait on in place of a count of frames: a size, and its pointer
//  position the same three frames running (a menu lays out over a few frames, its size then its children's places,
//  and scales in). settle keeps the frames before: zero it to start; it starts again if e changes
typedef struct {
    entity e;
    int2 position;
    byte held;
} zox_tst_ui_settle;

byte zox_tst_ui_settled(ecs* world, entity canvas, entity e, zox_tst_ui_settle* settle) {
    int2 position;
    if (!zox_valid(e) || !zox_tst_ui_pointer_position(world, canvas, e, &position) ||
        zox_getv(e, LayoutSize).x <= 0 || zox_getv(e, LayoutSize).y <= 0) {
        *settle = (zox_tst_ui_settle) { 0 };
        return 0;
    }
    if (settle->e != e || !int2_equals(settle->position, position)) {
        *settle = (zox_tst_ui_settle) { .e = e, .position = position };
        return 0;
    }
    return ++settle->held >= 2;
}

// moves the fake mouse, and sets its left button, it replaces the os mouse until zox_tst_mouse_end
static inline void zox_tst_mouse(
    int2 position,
    byte left)
{
    zox_mouse_fake = 1;
    zox_mouse_fake_position = position;
    zox_mouse_fake_left = left;
    zox_mouse_fake_right = 0;
}

// moves the fake mouse with its right button (left up)
static inline void zox_tst_mouse_right(
    int2 position,
    byte right)
{
    zox_tst_mouse(position, 0);
    zox_mouse_fake_right = right;
}

// scrolls the fake mouse's wheel (positive y is up), set it back to zero after a frame for one notch
static inline void zox_tst_mouse_wheel(int y) {
    zox_mouse_fake_wheel = (int2) { 0, y };
}

static inline void zox_tst_mouse_end() {
    zox_mouse_fake_wheel = int2_zero;
    zox_mouse_fake = 0;
    zox_mouse_fake_left = 0;
    zox_mouse_fake_right = 0;
}

// the player's mouse pointer zevice (the child that raycasts the ui)
entity zox_tst_mouse_pointer(
    ecs* world,
    entity player)
{
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    if (!zox_valid(mouse)) {
        return 0;
    }
    iter it2 = zox_children(world, mouse);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity e = it2.entities[j];
            if (zox_has(e, ZevicePointerPosition) && zox_has(e, Target)) {
                zox_children_end(it2);
                return e;
            }
        }
    }
    return 0;
}

// the ui element the player's mouse is over, 0 if none
entity zox_tst_mouse_target(
    ecs* world,
    entity player)
{
    const entity pointer = zox_tst_mouse_pointer(world, player);
    return zox_valid(pointer) ? zox_getv(pointer, Target) : 0;
}

// a button's state down or up, not this frame's edge
static inline byte zox_tst_button_held(byte state, byte down) {
    return !devices_get_pressed(state) == !down && !devices_get_pressed_this_frame(state) &&
        !devices_get_released_this_frame(state);
}

// the fake mouse taken in: the mouse's pointer at position, its left button down or up as set, this frame and the one
//  before (ZevicePointerOld): the frame that pressed or released it and the next are over, so the raycast, click
//  systems and what a click spawns have run on it. A step waits on this in place of holding the mouse a count of
//  frames. The local mouse, whoever's it is (on the start menu it's no player's yet)
byte zox_tst_mouse_taken(
    ecs* world,
    int2 position,
    byte left)
{
    const entity pointer = zox_valid(local_mouse) ? zox_get_child_by_id(world, local_mouse, zox_id(MousePointer)) : 0;
    return zox_valid(pointer) && int2_equals(zox_getv(pointer, ZevicePointerPosition), position) &&
        zox_tst_button_held(zox_getv(pointer, ZevicePointer), left) &&
        zox_tst_button_held(zox_getv(pointer, ZevicePointerOld), left);
}

static inline void zox_tst_touch(int2 screen_size, int2 position, byte down) {
    zox_touch_fake = 1;
    zox_touch_fake_count = down ? 1 : 0;
    zox_touch_fake_fingers[0] = (zox_touch_finger) {
        0,
        position.x / (float) screen_size.x,
        1 - position.y / (float) screen_size.y
    };
}

static inline void zox_tst_touch_end() {
    zox_touch_fake_count = 0;
    zox_touch_fake = 0;
}

entity zox_tst_touch_pointer(ecs* world, entity e) {
    if (zox_has(e, Disabled)) {
        return 0;
    }
    if (zox_has(e, Finger) && zox_has(e, ZevicePointerPosition) && zox_has(e, Target)) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity pointer = zox_tst_touch_pointer(world, it.entities[i]);
            if (zox_valid(pointer)) {
                return pointer;
            }
        }
    }
    return 0;
}

entity zox_tst_touch_target(ecs* world, entity player) {
    const entity pointer = zox_tst_touch_pointer(world, player);
    return zox_valid(pointer) ? zox_getv(pointer, Target) : 0;
}

// the player's MouseLock, -1 if it has no mouse
int zox_tst_mouse_lock(
    ecs* world,
    entity player)
{
    const entity mouse = zox_get_child_by_id(world, player, zox_id(Mouse));
    return zox_valid(mouse) ? zox_getv(mouse, MouseLock) : -1;
}

// a text drawn: shown, its characters set and refreshed, its own texture (if it has one) and each glyph's on the gpu
//  and meshed, for a test to wait on before it looks at it
byte zox_tst_ui_text_drawn(ecs* world, entity text) {
    if (!zox_valid(text) || (zox_has(text, Invisible) && zox_getv(text, Invisible)) || !zox_has(text, TextData) ||
        !zox_get(text, TextData)->length || zox_has(text, Refresh))
    {
        return 0;
    }
    if (zox_has(text, TextureData) && (!zox_has(text, TextureGPULink) || !zox_getv(text, TextureGPULink) ||
        zox_has(text, TextureDirty) || zox_has(text, MeshDirty)))
    {
        return 0;
    }
    int glyphs = 0;
    iter it = zox_children(world, text);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity glyph = it.entities[i];
            if (!zox_has(glyph, TextureData)) {
                continue;
            }
            glyphs++;
            if (!zox_has(glyph, TextureGPULink) || !zox_getv(glyph, TextureGPULink) || zox_has(glyph, TextureDirty) ||
                zox_has(glyph, MeshDirty))
            {
                zox_children_end(it);
                return 0;
            }
        }
    }
    return glyphs > 0;
}
