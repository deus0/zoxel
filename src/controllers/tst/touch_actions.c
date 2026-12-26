// tst: touch_actions, fake fingers select, hold, display and place an actionbar item
//  - run: bash bsh/tst.sh touch_actions
int zox_tst_ta_stage = 0;
int zox_tst_ta_frames = 0;
byte zox_tst_ta_touch_mode = 0, zox_tst_ta_found = 0;
int zox_tst_ta_buttons = -1;
int zox_tst_ta_index = -1;
entity zox_tst_ta_held = 0;
static entity zox_tst_ta_quick_held;
float2 zox_tst_ta_at;
static entity zox_tst_ta_icon, zox_tst_ta_frame, zox_tst_ta_slot, zox_tst_ta_item;
static byte zox_tst_ta_tooltip, zox_tst_ta_tooltip_positioned, zox_tst_ta_highlighted;
static byte zox_tst_ta_effect, zox_tst_ta_expanded, zox_tst_ta_orbited, zox_tst_ta_particles, zox_tst_ta_at_finger;
static byte zox_tst_ta_tap_color, zox_tst_ta_hold_color, zox_tst_ta_outward, zox_tst_ta_fading;
static byte zox_tst_ta_icon_visible, zox_tst_ta_icon_matches, zox_tst_ta_quantity, zox_tst_ta_effect_cleaned, zox_tst_ta_placed;
static byte zox_tst_ta_ripple_captured, zox_tst_ta_tap_captured, zox_tst_ta_ready_captured, zox_tst_ta_held_captured, zox_tst_ta_quantity_layered;
static byte zox_tst_ta_held_onscreen, zox_tst_ta_quantity_onscreen;
static float zox_tst_ta_radius, zox_tst_ta_rotation;
static int zox_tst_ta_hold_frozen;    // frames the hold was held still for its capture

#define zox_tst_ta_target 2
#define zox_tst_ta_next(stage) { zox_tst_ta_stage = stage; zox_tst_ta_frames = 0; return 0; }

static byte zox_tst_ta_text_drawn(ecs* world, entity text) {
    if (!zox_valid(text) || zox_has(text, Invisible) || !zox_has(text, TextData) ||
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
                return 0;
            }
        }
    }
    return glyphs > 0;
}

static int zox_tst_ta_particles_drawn(ecs* world) {
    const entity effect = zox_has(zox_tst_ta_icon, HoldEffectLink) ? zox_getv(zox_tst_ta_icon, HoldEffectLink) : 0;
    if (!zox_valid(effect)) {
        return 0;
    }
    int queued = 0;
    iter it = zox_children(world, effect);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity particle = it.entities[i];
            if (!zox_has(particle, Particle2D)) {
                continue;
            }
            for (int layer = 0; layer < max_layers2D; layer++) {
                for (int j = 0; j < zox_ui_render_queue[layer].count; j++) {
                    if (zox_ui_render_queue[layer].data[j].e == particle) {
                        queued++;
                        break;
                    }
                }
            }
        }
    }
    return queued;
}

static byte zox_tst_ta_texture_matches(ecs* world, entity icon, entity data) {
    entity texture = zox_valid(data) ? zox_get_link(world, data, TextureLink) : 0;
    if (!zox_valid(texture) && zox_valid(data)) {
        texture = string_hashmap_get(files_hashmap_textures, new_string_data("blank"));
    }
    if (!zox_valid(texture) || !zox_has(icon, TextureData) || !zox_has(texture, TextureData)) {
        return 0;
    }
    const TextureData* actual = zox_get(icon, TextureData);
    const TextureData* expected = zox_get(texture, TextureData);
    return int2_equals(zox_getv(icon, TextureSize), zox_getv(texture, TextureSize)) &&
        actual->length == expected->length && actual->length > 0 &&
        !memcmp(actual->value, expected->value, sizeof(color) * actual->length);
}

static byte zox_tst_ta_give_item(ecs* world, entity character) {
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    const entity realm = zox_get_link(world, character, RealmLink);
    entity stackable = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !stackable; i++) {
            if (zox_has(it.entities[i], Item) && zox_has(it.entities[i], Quantity)) {
                stackable = it.entities[i];
            }
        }
    }
    entity slots[zox_children_capacity];
    const uint count = zox_valid(actionbar) ? zox_get_children(world, actionbar, slots, zox_children_capacity) : 0;
    if (!zox_valid(stackable) || count <= zox_tst_ta_target) {
        return 0;
    }
    zox_tst_ta_slot = slots[zox_tst_ta_target];
    zox_tst_ta_item = spawn_user_item(world, character, stackable);
    zox_setv(zox_tst_ta_item, Quantity, 3);
    zox_set_link(world, zox_tst_ta_slot, DataLink, zox_tst_ta_item);
    zox_add(zox_tst_ta_slot, DataDirty);
    return 1;
}

static void zox_tst_ta_track_effect(ecs* world, entity canvas) {
    const entity effect = zox_has(zox_tst_ta_icon, HoldEffectLink) ? zox_getv(zox_tst_ta_icon, HoldEffectLink) : 0;
    if (!zox_valid(effect)) {
        return;
    }
    const float2 origin = zox_getv(effect, Position2);
    iter children = zox_children(world, effect);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity particle = children.entities[i];
            if (!zox_has(particle, Particle2D)) {
                continue;
            }
            if (zox_has(particle, FillColor)) {
                const color tint = zox_getv(particle, FillColor);
                zox_tst_ta_tap_color |= zox_tst_ta_stage == 3 && color_equals(tint, ((color) { 255, 180, 64, 255 }));
                zox_tst_ta_hold_color |= zox_tst_ta_stage == 4 && color_equals(tint, ((color) { 64, 240, 220, 255 }));
            }
            const float alpha = zox_getv(particle, Alpha);
            zox_tst_ta_fading |= alpha > 0 && alpha < 0.8f;
            const float2 radial = float2_sub(zox_getv(particle, Position2), origin);
            const float2 velocity = zox_getv(particle, Velocity2D);
            zox_tst_ta_outward |= radial.x * velocity.x + radial.y * velocity.y > 0;
        }
    }
    iter loose = ecs_each_id(world, ecs_id(Particle2D));
    while (zox_each_next(loose)) {
        for (int i = 0; i < loose.count; i++) {
            const entity particle = loose.entities[i];
            if (!zox_has(particle, Particle2D) || !zox_has(particle, FillColor)) {
                continue;
            }
            const color tint = zox_getv(particle, FillColor);
            zox_tst_ta_tap_color |= zox_tst_ta_stage == 3 && color_equals(tint, ((color) { 255, 180, 64, 255 }));
            zox_tst_ta_hold_color |= zox_tst_ta_stage == 4 && color_equals(tint, ((color) { 64, 240, 220, 255 }));
        }
    }
    const float radius = zox_getv(effect, ParticleRing).x;
    const float rotation = zox_getv(effect, Rotation2);
    if (!zox_tst_ta_effect) {
        zox_tst_ta_effect = 1;
        zox_tst_ta_radius = radius;
        zox_tst_ta_rotation = rotation;
    } else {
        zox_tst_ta_expanded |= radius > zox_tst_ta_radius;
        zox_tst_ta_orbited |= fabsf(rotation - zox_tst_ta_rotation) > 0.01f;
    }
    zox_tst_ta_particles |= zox_get_children_count(world, effect) > 0;
    CanvasViewport viewport;
    if (get_canvas_viewport(world, canvas, &viewport) && viewport.size.x > 0 && viewport.size.y > 0) {
        const float2 expected = {
            (zox_tst_ta_at.x - 0.5f) * viewport.aspect_ratio,
            0.5f - zox_tst_ta_at.y
        };
        const float2 actual = zox_getv(effect, Position2);
        zox_tst_ta_at_finger |= fabsf(actual.x - expected.x) <= 0.002f && fabsf(actual.y - expected.y) <= 0.002f;
    }
}

byte zox_tst_touch_actions_ready(ecs* world) {
    if (zox_tst_ta_stage == 0) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        const entity character = zox_get_link(world, dbg_player, CharacterLink);
        zox_tst_check(zox_tst_ta_give_item(world, character), "no stackable item could be added to the actionbar fixture");
        zox_tst_ta_next(1);
    }
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    if (!zox_valid(character) || !zox_valid(canvas) || !zox_valid(local_touchscreen)) {
        zox_tst_waiting = "the player's character, canvas and touchscreen";
        return 0;
    }
    zox_tst_ta_frames++;
    // progress: each stage's conditions met, its hold's time (a stage of seconds a frame, loaded, isn't a stall)
    if (zox_tst_ta_stage < 3) {
        zox_tst_progress(zox_tst_ta_stage);
    }
    if (zox_tst_ta_stage == 1) {
        zox_tst_waiting = "a tap to switch to touch input";
        zox_tst_tp_touch(0.5f, 0.5f, zox_tst_ta_frames < 3);
        const entity touch_ui = zox_get_child_by_id(world, canvas, zox_id(MenuPlayTouch));
        if (zox_getv(dbg_player, DeviceMode) == zox_device_mode_touchscreen && zox_valid(touch_ui)) {
            zox_tst_ta_touch_mode = 1;
            zox_tst_ta_buttons = (int) zox_get_children_count(world, touch_ui);
            zox_tst_ta_next(2);
        }
        return 0;
    }
    if (zox_tst_ta_stage == 2) {
        zox_tst_waiting = "the actionbar item icon and tooltip";
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
        zox_tst_ta_icon = zox_valid(menu) ? zox_tst_split_find_icon(world, menu, zox_tst_ta_slot) : 0;
        int2 at;
        if (!zox_tst_ta_icon || zox_has(zox_tst_ta_icon, DataDirty) || zox_has(zox_tst_ta_icon, DataUpdate) ||
            zox_has(zox_tst_ta_icon, TextureDirty) || zox_has(zox_tst_ta_icon, MeshDirty) ||
            !zox_tst_ui_pointer_position(world, canvas, zox_tst_ta_icon, &at))
        {
            return 0;
        }
        const int2 size = zox_getv(canvas, LayoutSize);
        zox_tst_ta_at = (float2) { (at.x + 0.5f) / size.x, 1 - (at.y + 0.5f) / size.y };
        zox_tst_ta_frame = zox_get_parent(world, zox_tst_ta_icon);
        zox_tst_ta_found = 1;
        zox_tst_ta_next(3);
    }
    if (zox_tst_ta_stage == 3) {
        zox_tst_waiting = "a quick tap's selection, tooltip and frame highlight";
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
        const entity current = zox_valid(menu) ? zox_tst_split_find_icon(world, menu, zox_tst_ta_slot) : 0;
        int2 pointer;
        if (zox_valid(current) && current != zox_tst_ta_icon &&
            zox_tst_ui_pointer_position(world, canvas, current, &pointer))
        {
            zox_tst_ta_icon = current;
            zox_tst_ta_frame = zox_get_parent(world, current);
            const int2 size = zox_getv(canvas, LayoutSize);
            zox_tst_ta_at = (float2) { (pointer.x + 0.5f) / size.x, 1 - (pointer.y + 0.5f) / size.y };
        }
        zox_tst_tp_touch(zox_tst_ta_at.x, zox_tst_ta_at.y, zox_tst_ta_frames < 3);
        zox_tst_ta_track_effect(world, canvas);
        if (!zox_tst_ta_ripple_captured && zox_tst_ta_particles_drawn(world) >= 8) {
            zox_tst_ta_ripple_captured = 1;
            zox_tst_ui_capture("touch_ripple.bmp");
            return 0;
        }
        const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
        if (zox_valid(tooltip) && zox_has(tooltip, TextData) && !zox_has(tooltip, Invisible) && zox_get(tooltip, TextData)->length) {
            zox_tst_ta_tooltip = 1;
            CanvasViewport viewport;
            if (get_canvas_viewport(world, canvas, &viewport)) {
                const int4 tip = get_element_pointer_bounds(world, &viewport, tooltip, zox_getv(tooltip, Position2), zox_getv(tooltip, LayoutSize));
                const int4 icon = get_element_pointer_bounds(world, &viewport, zox_tst_ta_icon, zox_getv(zox_tst_ta_icon, Position2), zox_getv(zox_tst_ta_icon, LayoutSize));
                zox_tst_ta_tooltip_positioned = tip.z >= icon.w || tip.w <= icon.z;
            }
        }
        zox_tst_ta_highlighted = zox_getv(zox_tst_ta_frame, ActiveState) &&
            !color_equals(zox_getv(zox_tst_ta_frame, OutlineColor), zox_getv(zox_tst_ta_frame, ElementOutlineColor));
        zox_tst_ta_index = zox_getv(character, ActionIndex);
        zox_tst_ta_quick_held = zox_tst_split_mouse_data(world, canvas);
        zox_tst_progress(3000 + (zox_tst_ta_index == zox_tst_ta_target) + zox_tst_ta_tooltip + zox_tst_ta_tooltip_positioned +
            zox_tst_ta_highlighted + zox_tst_ta_tap_color + (zox_tst_ta_tooltip && zox_tst_ta_text_drawn(world, tooltip)) +
            zox_tst_ta_tap_captured);
        if (zox_tst_ta_frames == 10 || zox_tst_ta_frames == 60) {
            const entity target = zox_tst_touch_target(world, dbg_player);
            zox_log("[tst] touch quick tap: action [%i], held [%lu], target [%s], same [%i], select [%i], tooltip [%i %i], highlight [%i], tooltip entity [%lu], invisible [%i], text [%i], y [%.1f / %.1f]",
                zox_tst_ta_index, zox_tst_ta_quick_held, zox_getn(target), target == zox_tst_ta_icon,
                zox_getv(zox_tst_ta_icon, SelectState), zox_tst_ta_tooltip, zox_tst_ta_tooltip_positioned,
                zox_tst_ta_highlighted, tooltip, zox_valid(tooltip) && zox_has(tooltip, Invisible),
                zox_valid(tooltip) && zox_has(tooltip, TextData) ? zox_get(tooltip, TextData)->length : -1,
                zox_valid(tooltip) ? zox_getv(tooltip, Position2).y : 0, zox_getv(zox_tst_ta_icon, Position2).y);
        }
        if (zox_tst_ta_index == zox_tst_ta_target && zox_tst_ta_tooltip && zox_tst_ta_tooltip_positioned && zox_tst_ta_highlighted &&
            zox_tst_ta_tap_color) {
            if (!zox_tst_ta_text_drawn(world, tooltip)) {
                return 0;
            }
            if (!zox_tst_ta_tap_captured) {
                zox_tst_ta_tap_captured = 1;
                zox_tst_ui_capture("touch_tap.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
            zox_setv(dbg_player, PlayerState, zox_player_state_paused);
            zox_tst_ta_next(4);
        }
        return 0;
    }
    const entity mouse = get_player_data_mouse(world, dbg_player);
    if (zox_tst_ta_stage == 4) {
        zox_tst_waiting = "the hold's expanding orbit and item pickup";
        zox_tst_tp_touch(zox_tst_ta_at.x, zox_tst_ta_at.y, 1);
        zox_tst_ta_track_effect(world, canvas);
        const float held = zox_valid(zox_tst_ta_icon) && zox_has(zox_tst_ta_icon, HoldTime) ? zox_getv(zox_tst_ta_icon, HoldTime) : 0;
        zox_tst_progress(4000 + held * 1000 + zox_tst_ta_hold_frozen + zox_tst_ta_ready_captured);
        // touch_hold.bmp, the ring half way: the hold held still till 8 of its dots are drawn, 30 frames at most (at a few
        //  frames a second its dots fade on the wall clock before their meshes are made: it held still forever)
        if (zox_tst_ta_expanded && held >= ui_hold_click_delay * 0.5f && !zox_tst_ta_ready_captured) {
            const int drawn = zox_tst_ta_particles_drawn(world);
            if (drawn < 8 && zox_tst_ta_hold_frozen++ < 30) {
                zox_set_enabled(hold_click_system, 0);
                return 0;
            }
            zox_tst_ta_ready_captured = 1;
            if (drawn >= 8) {
                zox_tst_ui_capture("touch_hold.bmp");
                return 0;
            }
            zox_log("[tst] touch_hold.bmp not captured: [%i] of the hold's dots drawn in [30] frames", drawn);
        }
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_set_enabled(hold_click_system, 1);
        if (zox_valid(mouse) && zox_get_link(world, mouse, DataLink) == zox_tst_ta_item) {
            zox_tst_ta_held = zox_tst_ta_item;
            zox_tst_ta_next(5);
        }
        return 0;
    }
    if (zox_tst_ta_stage == 5) {
        zox_tst_waiting = "the held item's icon, quantity and effect cleanup";
        zox_tst_tp_touch(zox_tst_ta_at.x, zox_tst_ta_at.y, 0);
        if (!zox_valid(mouse) || zox_get_link(world, mouse, DataLink) != zox_tst_ta_item) {
            return 0;
        }
        zox_tst_ta_icon_visible = !zox_has(mouse, Invisible);
        zox_tst_ta_icon_matches = zox_tst_ta_texture_matches(world, mouse, zox_tst_ta_item);
        const entity label = zox_get_child_by_id(world, mouse, zox_id(Text));
        zox_tst_ta_quantity = zox_valid(label) && zox_has(label, TextData) && is_zext(zox_get(label, TextData), "x3");
        zox_tst_ta_quantity_layered = zox_valid(label) && zox_getv(label, Layer) > zox_getv(mouse, Layer);
        CanvasViewport viewport;
        if (get_canvas_viewport(world, canvas, &viewport)) {
            const int4 held_bounds = get_element_pointer_bounds(world, &viewport, mouse, zox_getv(mouse, Position2),
                zox_getv(mouse, LayoutSize));
            const int4 label_bounds = get_element_pointer_bounds(world, &viewport, label, zox_getv(label, Position2),
                zox_getv(label, LayoutSize));
            zox_tst_ta_held_onscreen = held_bounds.x >= viewport.position.x && held_bounds.y <= viewport.position.x + viewport.size.x &&
                held_bounds.z >= viewport.position.y && held_bounds.w <= viewport.position.y + viewport.size.y;
            zox_tst_ta_quantity_onscreen = label_bounds.x >= viewport.position.x &&
                label_bounds.y <= viewport.position.x + viewport.size.x && label_bounds.z >= viewport.position.y &&
                label_bounds.w <= viewport.position.y + viewport.size.y;
        }
        zox_tst_ta_effect_cleaned = !zox_has(zox_tst_ta_icon, HoldEffectLink) || !zox_getv(zox_tst_ta_icon, HoldEffectLink);
        zox_tst_progress(5000 + zox_tst_ta_icon_visible + zox_tst_ta_icon_matches + zox_tst_ta_quantity +
            zox_tst_ta_effect_cleaned + zox_tst_ta_text_drawn(world, label) + zox_tst_ta_held_captured);
        if (zox_tst_ta_icon_visible && zox_tst_ta_icon_matches && zox_tst_ta_quantity && zox_tst_ta_effect_cleaned) {
            if (!zox_has(mouse, TextureGPULink) || !zox_getv(mouse, TextureGPULink) || zox_has(mouse, TextureDirty) ||
                zox_has(mouse, MeshDirty) ||
                !zox_tst_ta_text_drawn(world, label))
            {
                return 0;
            }
            if (!zox_tst_ta_held_captured) {
                zox_tst_ta_held_captured = 1;
                zox_tst_ui_capture("touch_held.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
            zox_tst_ta_next(6);
        }
        return 0;
    }
    zox_tst_waiting = "a completed hold placing the held item back";
    zox_tst_tp_touch(zox_tst_ta_at.x, zox_tst_ta_at.y, 1);
    const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
    const entity icon = zox_valid(menu) ? zox_tst_split_find_icon(world, menu, zox_tst_ta_slot) : 0;
    zox_tst_progress(6000 + (zox_valid(icon) && zox_has(icon, HoldTime) ? zox_getv(icon, HoldTime) * 1000 : 0));
    if (zox_valid(mouse) && !zox_get_link(world, mouse, DataLink) &&
        zox_get_link(world, zox_tst_ta_slot, DataLink) == zox_tst_ta_item)
    {
        zox_tst_ta_placed = 1;
        zox_touch_fake = 0;
        return 1;
    }
    return 0;
}

void zox_tst_touch_actions_check(ecs* world) {
    (void) world;
    zox_touch_fake = 0;
    zox_set_enabled(hold_click_system, 1);
    zox_tst_check(zox_tst_ta_touch_mode, "a tap didn't switch the device mode to touchscreen");
    zox_tst_check(zox_tst_ta_buttons == 5, "the touch ui has [%i] buttons, not 5", zox_tst_ta_buttons);
    zox_tst_check(zox_tst_ta_found, "no icon on screen for the actionbar's slot [%i]", zox_tst_ta_target);
    zox_tst_check(zox_tst_ta_index == zox_tst_ta_target, "tapped action [%i], the action is [%i]", zox_tst_ta_target, zox_tst_ta_index);
    zox_tst_check(!zox_tst_ta_quick_held, "the quick tap picked up the item instead of selecting it");
    zox_tst_check(zox_tst_ta_tooltip && zox_tst_ta_tooltip_positioned, "the quick tap had no visible tooltip above or below its icon");
    zox_tst_check(zox_tst_ta_highlighted, "the selected icon's frame was not highlighted");
    zox_tst_check(zox_tst_ta_held == zox_tst_ta_item, "the completed hold did not pick up the actionbar item");
    zox_tst_check(zox_tst_ta_effect && zox_tst_ta_particles, "the hold emitted no 2D particles");
    zox_tst_check(zox_tst_ta_expanded, "the hold particle ring did not expand");
    zox_tst_check(zox_tst_ta_orbited, "the hold particle ring did not rotate");
    zox_tst_check(zox_tst_ta_at_finger, "the hold effect did not follow the finger");
    zox_tst_check(zox_tst_ta_tap_color, "quick-tap particles were not amber");
    zox_tst_check(zox_tst_ta_hold_color, "sustained-hold particles were not cyan");
    zox_tst_check(zox_tst_ta_fading, "ripple particles never faded through partial transparency");
    zox_tst_check(zox_tst_ta_outward, "the hold particles had no outward motion from the rim");
    zox_tst_check(zox_tst_ta_icon_visible && zox_tst_ta_icon_matches, "the held item showed an empty or wrong icon");
    zox_tst_check(zox_tst_ta_quantity, "the held item had no quantity label");
    zox_tst_check(zox_tst_ta_quantity_layered, "the held item's quantity draws underneath its icon");
    zox_tst_check(zox_tst_ta_held_onscreen, "the held item's icon is outside its canvas");
    zox_tst_check(zox_tst_ta_quantity_onscreen, "the held item's quantity is outside its canvas");
    zox_tst_check(zox_tst_ta_effect_cleaned, "the completed hold left its particle emitter behind");
    zox_tst_check(zox_tst_ta_placed, "the next quick tap did not place the held item");
}
