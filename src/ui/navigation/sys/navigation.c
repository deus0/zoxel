// an element's centre in the canvas's shared layout coordinates, accumulating its parents' layout and anchors
static inline byte navigation_centre(ecs* world, entity canvas, entity e, float2* centre) {
    if (!zox_has(e, LayoutPosition) || !zox_has(e, LayoutSize)) {
        return 0;
    }
    float2 position = int2_to_float2(zox_getv(e, LayoutPosition));
    entity child = e;
    for (entity parent = zox_get_parent(world, child); zox_valid(parent); child = parent, parent = zox_get_parent(world, parent)) {
        if (zox_has(child, Anchor) && zox_has(parent, LayoutSize)) {
            const float2 anchor = zox_getv(child, Anchor);
            const float2 size = int2_to_float2(zox_getv(parent, LayoutSize));
            position.x += size.x * (anchor.x - 0.5f);
            position.y += size.y * (anchor.y - 0.5f);
        }
        if (zox_has(parent, ListScrollX)) {
            position.x -= zox_getv(parent, ListScrollX);
        }
        if (parent == canvas) {
            *centre = position;
            return 1;
        }
        if (zox_has(parent, LayoutPosition)) {
            position = float2_add(position, int2_to_float2(zox_getv(parent, LayoutPosition)));
        }
    }
    return 0;
}

static inline byte navigation_in_hidden(ecs* world, entity e, entity window);

// the closest element that way across every open window of its canvas, including its own; dir is in layout space, y up
static entity navigation_step_canvas(ecs* world, entity current, entity window, float2 dir) {
    const entity canvas = zox_get_parent_by_id(world, window, zox_id(Canvas));
    float2 from;
    if (!zox_valid(canvas) || !navigation_centre(world, canvas, current, &from)) {
        return 0;
    }
    entity best = 0;
    float best_score = 0;
    iter it = zox_children(world, canvas);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity other = it.entities[i];
            if (!zox_has(other, Window) || zox_has(other, UIClosing)) {
                continue;
            }
            entity elements[zox_children_capacity];
            const uint count = zox_get_children_by_id_recursive(world, other, elements, zox_children_capacity,
                zox_id(NavigationElement), 0);
            for (uint j = 0; j < count; j++) {
                if (elements[j] == current || navigation_in_hidden(world, elements[j], other)) {
                    continue;
                }
                float2 to;
                if (!navigation_centre(world, canvas, elements[j], &to)) {
                    continue;
                }
                const float2 d = { to.x - from.x, to.y - from.y };
                const float along = d.x * dir.x + d.y * dir.y;
                if (along <= 0) {
                    continue;
                }
                // straight that way first: across counts double
                const float score = along + 2 * float_abs(d.x * dir.y - d.y * dir.x);
                if (!best || score < best_score) {
                    best = elements[j];
                    best_score = score;
                }
            }
        }
    }
    return best;
}

// an element inside a hidden part of its window (a tab not shown: its scrollview Invisible), not navigated to;
//  its own Invisible (scrolled out of its list) isn't, the list scrolls to it (scroll_list_to_child)
static inline byte navigation_in_hidden(ecs* world, entity e, entity window) {
    for (entity p = zox_get_parent(world, e); zox_valid(p) && p != window; p = zox_get_parent(world, p)) {
        if (zox_has(p, Invisible) && zox_getv(p, Invisible)) {
            return 1;
        }
    }
    return 0;
}

// the shown tab's button among a window's navigation elements, 0 if it has no tabs
static inline entity navigation_active_tab(ecs* world, const entity* children, uint count) {
    for (uint k = 0; k < count; k++) {
        if (zox_has(children[k], TabButton) && zox_getv(children[k], ActiveState)) {
            return children[k];
        }
    }
    return 0;
}

// the stick picks the closest NavigationElement that way across its canvas, in its window or another open one; a stick's
//  x as SDL has it, right is -x
// todo: fix this, Target moved to zevices
void element_navigation_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(NavigatorState);
    zox_sys_out(NavigatorTimer);
    zox_sys_out(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Target, current);
        zox_sys_o(NavigatorState, state);
        zox_sys_o(NavigatorTimer, timer);
        // Navigation needs a current selection
        if (!zox_valid(current->value)) {
            continue;
        }
        entity player = zox_get_parent(world, e);
        if (!zox_valid(player) ||
            !zox_has(player, DeviceMode)
        ) {
            zox_loge("Invalid Player on [Navigator]");
            continue;
        }
        byte device_mode = zox_getv(player, DeviceMode);
        if (device_mode != zox_device_mode_gamepad &&
            !(keyboard_navigation_mode &&
            device_mode == zox_device_mode_keyboardmouse))
        {
            if (!state->value) {
                state->value = 1;
                timer->value = 0;
            }
            continue;
        }
        // Get Input for Navigation
        float2 left_stick = float2_zero;
        uint children_capacity = zox_children_capacity;
        entity zevices[children_capacity];
        uint zevices_length = zox_get_children(
            world,
            e,
            zevices,
            children_capacity);
        for (uint k = 0; k < zevices_length; k++) {
            entity e3 = zevices[k];
            if (zox_has(e3, Disabled)) {
                continue;
            }
            if (zox_has(e3, ZeviceStick)) {
                float2 stick = zox_getv(e3, ZeviceStick);
                left_stick.x += stick.x;
                left_stick.y += stick.y;
            } else if (zox_has(e3, ZeviceButton) && zox_has(e3, RealButtonIndex) &&
                devices_get_pressed(zox_getv(e3, ZeviceButton)))
            {
                switch (zox_getv(e3, RealButtonIndex)) {
                    case zox_btn_dpad_up: left_stick.y += 1; break;
                    case zox_btn_dpad_down: left_stick.y -= 1; break;
                    case zox_btn_dpad_left: left_stick.x += 1; break;
                    case zox_btn_dpad_right: left_stick.x -= 1; break;
                }
            }
        }
        /*if (zox_has(e2, Keyboard)) {
            const Keyboard* keyboard = zox_get(e2, Keyboard);
            if (keyboard->down.is_pressed) {
                left_stick.y -= 1;
            } else if (keyboard->up.is_pressed) {
                left_stick.y += 1;
            } else if (keyboard->left.is_pressed) {
                left_stick.x -= 1;
            } else if (keyboard->right.is_pressed) {
                left_stick.x += 1;
            }
        }*/
        if (dbg_log >= 2) {
            zox_log("Navigator Navigating [%s] state [%i] stick [%f] timer [%f]",
                zox_getn(e),
                state->value,
                left_stick.y,
                timer->value);
        }
        if (dbg_log) {
            zox_log("Navigator Navigating [%s] state [%i] stick [%f] timer [%f]",
                zox_getn(e),
                state->value,
                left_stick.y,
                timer->value);
        }
        const byte sideways = float_abs(left_stick.x) > float_abs(left_stick.y);
        const float amount = sideways ? float_abs(left_stick.x) : float_abs(left_stick.y);
        // If no input
        if (amount <= restore_joystick_cutoff) {
            timer->value = 0;
            if (state->value) {
                state->value = 0;
                zox_log("Released Navigation");
            }
            continue;
        }
        // if stops input
        if (state->value) {
            // zox_log("Going Down Town %f : %i", left_stick.y, state->value);
            // here we are waiting for gamepad to stop moving, as didn't start within gamepad mode
            continue;
        }
        // If no input, reset timer
        else if (amount < ui_navigation_joystick_cutoff) {
            timer->value = 0;
            continue;
        }
        // If timer still cooling down, continue
        else if (timer->value > 0) {
            timer->value -= delta_time;
            if (timer->value < 0) {
                timer->value = 0;
            }
            continue;
        }
        if (dbg_log) {
            zox_log("Navigator Navigating [%s]",
                zox_getn(e));
        }
        entity window = zox_get_parent_by_id(
            world,
            current->value,
            zox_id(Window));
        entity children[zox_children_capacity];
        uint children_length = zox_get_children_by_id_recursive(
            world,
            window,
            children,
            zox_children_capacity,
            zox_id(NavigationElement), 0);
        // a hidden tab's elements aren't there to step to
        uint shown_length = 0;
        for (uint k = 0; k < children_length; k++) {
            if (children[k] == current->value || !navigation_in_hidden(world, children[k], window)) {
                children[shown_length++] = children[k];
            }
        }
        children_length = shown_length;
        entity target = 0;
        int direction = 0;
        if (sideways) {
            direction = left_stick.x < 0 ? 1 : -1;
        } else if (left_stick.y >= ui_navigation_joystick_cutoff) {
            direction = -1;
        } else if (left_stick.y <= -ui_navigation_joystick_cutoff) {
            direction = 1;
        }
        if (!direction) {
            continue;
        }
        if (sideways && (zox_has(current->value, SliderLabel) || zox_has(current->value, SlideBounds))) {
            continue;
        }
        const float2 dir = sideways ? (float2) { direction, 0 } : (float2) { 0, direction < 0 ? 1 : -1 };
        // a tab strip is a row (LB and RB step it: navigation_tabs_system): down from a tab, its list's first, up from
        //  there, the shown tab
        if (zox_has(current->value, TabButton) && !sideways && direction > 0) {
            for (uint j = 0; j < children_length && !target; j++) {
                if (!zox_has(children[j], TabButton)) {
                    target = children[j];
                }
            }
        } else {
            target = navigation_step_canvas(world, current->value, window, dir);
        }
        if (target && target != current->value) {
            raycaster_select_element(
                world,
                e,
                target);
            scroll_list_to_child(world, target);    // a list's hidden element scrolled into view (2D and 3D)
            if (timer->value < -ui_navigation_timing / 2) {
                timer->value = ui_navigation_timing;
            } else {
                timer->value += ui_navigation_timing;
            }
            if (dbg_log) {
                zox_log("New Navigation Target UI [%s]",
                    zox_getn(target));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(element_navigation_system);
