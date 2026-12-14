// Dragging a scrollbar's handle scrolls its list, by how far the handle is along the scrollbar
void scrollbar_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DraggableState);
    zox_sys_in(LayoutPosition);
    zox_sys_in(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DraggableState, state);
        zox_sys_i(LayoutPosition, position);
        zox_sys_i(LayoutSize, size);
        if (!state->value) {
            continue;
        }
        const entity scrollview = zox_get_link(world, e, ScrollviewLink);
        const entity scrollbar = zox_get_parent(world, e);
        if (!zox_valid(scrollview) || !zox_valid(scrollbar) || !zox_has(scrollbar, LayoutSize)) {
            zox_loge("Scrollbar handle [%s] has no scrollview or scrollbar", zox_getn(e));
            continue;
        }
        const entity list = zox_get_link(world, scrollview, ListUILink);
        if (!zox_valid(list)) {
            continue;
        }
        if (zox_has(scrollbar, HorizontalScrollbar)) {
            const int4 constraints = zox_getv(e, LayoutConstraints);
            const int travel = constraints.y - constraints.x;
            if (travel > 0 && !zox_getv(e, Invisible)) {
                const float2 bounds = zox_getv(e, SlideBounds);
                const float fraction = (position->value.x - constraints.x) / (float) travel;
                const int offset = (int) roundf(bounds.x + fraction * (bounds.y - bounds.x));
                if (zox_getv(list, ListScrollX) != offset) {
                    zox_setv(list, ListScrollX, offset);
                }
            }
            continue;
        }
        if (zox_has(list, ListFreeform)) {
            const int4 constraints = zox_getv(e, LayoutConstraints);
            const int travel = constraints.w - constraints.z;
            if (travel > 0 && !zox_getv(e, Invisible)) {
                const float2 bounds = zox_getv(e, SlideBounds);
                const float fraction = (constraints.w - position->value.y) / (float) travel;
                const int offset = (int) roundf(bounds.x + fraction * (bounds.y - bounds.x));
                if (!zox_has(list, ListScrollY) || zox_getv(list, ListScrollY) != offset) {
                    zox_setv(list, ListScrollY, offset);
                }
            }
            continue;
        }
        if (zox_has(list, VirtualList)) {
            const int4 limits = zox_getv(e, LayoutConstraints);
            if (limits.w > limits.z) {
                scroll_virtual_list_fraction(world, list, (limits.w - position->value.y) / (float) (limits.w - limits.z));
            }
            continue;
        }
        // travel: how far the handle can move, none if the list fits
        const int travel = zox_getv(scrollbar, LayoutSize).y - size->value.y;
        if (travel <= 0) {
            continue;
        }
        // the top of the scrollbar is start 0
        const float percentage = (travel / 2 - position->value.y) / (float) travel;
        const int max_start = get_scrollview_max_start(world, list);
        set_scrollview_start(world, scrollview, (int) round(max_start * percentage), 0);
    }
    zox_sys_on_end();
} zoxd_system(scrollbar_system);

// is e the ancestor, or one of its descendants
static inline byte is_ui_within(
    ecs* world,
    entity e,
    entity ancestor)
{
    for (int depth = 0; zox_valid(e) && depth < 32; depth++) {
        if (e == ancestor) {
            return 1;
        }
        e = zox_get_parent(world, e);
    }
    return 0;
}

// scrolls a scrollview's list by notches (a mouse wheel's, a stick's steps), up (positive) to the top: rows, or a
//  tenth of a freeform list
void scrollview_scroll(ecs* world, entity scrollview, int notches) {
    const entity list = zox_get_link(world, scrollview, ListUILink);
    if (!zox_valid(list)) {
        return;
    }
    if (zox_has(list, VirtualList)) {
        scroll_virtual_list_rows(world, list, -notches);
    } else if (zox_has(list, ListFreeform)) {
        const entity bar = zox_get_child_by_id(world, scrollview, zox_id(Scrollbar));
        const entity handle = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle)) : 0;
        const float2 bounds = zox_valid(handle) ? zox_getv(handle, SlideBounds) : float2_zero;
        const int current = zox_has(list, ListScrollY) ? zox_getv(list, ListScrollY) : 0;
        const int step = int_max(1, zox_getv(list, LayoutSize).y / 10);
        const int offset = int_clamp(current - notches * step, bounds.x, bounds.y);
        if (current != offset) {
            zox_setv(list, ListScrollY, offset);
            zox_add(list, ListPositionDirty);
        }
    } else {
        set_scrollview_start(world, scrollview, zox_getv(list, ListStart) - notches, 1);
    }
}

// The mouse wheel scrolls the scrollview under the pointer, one element per notch
//  - the topmost shown scrollview the pointer is inside, also between its list elements
//  - unless the pointer is over ui unrelated to it, i.e. another window on top of it
//      (its own elements, and the window body behind it, don't block it)
void scrollview_wheel_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZeviceWheel);
    zox_sys_in(ZevicePointerPosition);
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZeviceWheel, wheel);
        zox_sys_i(ZevicePointerPosition, pointer);
        zox_sys_i(Target, target);
        if (!wheel->value.y) {
            continue;
        }
        const entity device = zox_get_parent(world, e);
        const entity player = zox_valid(device) ? zox_get_parent(world, device) : 0;
        const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        CanvasViewport viewport;
        if (!get_canvas_viewport(world, canvas, &viewport)) {
            continue;
        }
        entity scrollview = 0;
        int top_layer = -1;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            zox_sys_in_2(LayoutSize);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(Position2, position2);
                zox_sys_i_2(LayoutSize, size2);
                const entity e2 = it2.entities[j];
                // a hidden one (a window's other tabs, all in the same place: the wheel took a hidden tab's)
                if (zox_has(e2, Invisible) && zox_getv(e2, Invisible)) {
                    continue;
                }
                if (zox_get_parent_by_id(world, e2, zox_id(Canvas)) != canvas) {
                    continue;
                }
                const int4 bounds = get_element_pointer_bounds(world, &viewport, e2, position2->value, size2->value);
                if (!is_in_pointer_bounds(bounds, pointer->value)) {
                    continue;
                }
                const entity list = zox_get_link(world, e2, ListUILink);
                const int layer = zox_valid(list) && zox_has(list, Layer) ? zox_getv(list, Layer) : 0;
                if (layer > top_layer) {
                    top_layer = layer;
                    scrollview = e2;
                }
            }
        }
        zox_sys_query_end();
        if (!scrollview) {
            continue;
        }
        if (zox_valid(target->value) &&
            !is_ui_within(world, target->value, scrollview) &&
            !is_ui_within(world, scrollview, target->value))
        {
            continue;
        }
        scrollview_scroll(world, scrollview, wheel->value.y);
    }
    zox_sys_on_end();
} zoxd_system(scrollview_wheel_system);

// the scrollview a ui is in (its list's, or a window's with one), 0 if none
static inline entity scrollview_of(ecs* world, entity e) {
    for (int depth = 0; zox_valid(e) && depth < 32; depth++) {
        if (zox_valid(zox_get_link(world, e, ListUILink))) {
            return e;
        }
        const entity scrollview = zox_get_link(world, e, ScrollviewLink);
        if (zox_valid(scrollview)) {
            return scrollview;
        }
        e = zox_get_parent(world, e);
    }
    return 0;
}

// a pointer's stick: its device's (an XR hand's), y up; none for a navigator's (its stick moves the selection)
static inline float pointer_stick_y(ecs* world, entity pointer) {
    const entity device = zox_get_parent(world, pointer);
    if (!zox_valid(device) || zox_valid(zox_get_child_by_id(world, device, zox_id(DeviceNavigator)))) {
        return 0;
    }
    const entity stick = zox_get_child_by_id(world, device, zox_id(ZeviceStick));
    return zox_valid(stick) ? zox_getv(stick, ZeviceStick).y : 0;
}

// A pointer's stick (an XR hand's, its ray on a list) scrolls what it points at, as a mouse wheel: a row a step,
//  repeated while held (NavigatorTimer: the navigator's delay, then its timing)
void scrollview_stick_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Target, target);
        const float y = pointer_stick_y(world, e);
        const entity scrollview = float_abs(y) >= ui_navigation_joystick_cutoff ? scrollview_of(world, target->value) : 0;
        const double timer = zox_has(e, NavigatorTimer) ? zox_getv(e, NavigatorTimer) : -1;
        if (!scrollview) {
            if (timer != -1) {
                zox_setv(e, NavigatorTimer, -1);
            }
        } else if (timer > 0) {
            zox_setv(e, NavigatorTimer, timer - zox_delta_time);
        } else {
            scrollview_scroll(world, scrollview, y > 0 ? 1 : -1);
            zox_setv(e, NavigatorTimer, timer < 0 ? ui_navigation_delay : ui_navigation_timing);
        }
    }
    zox_sys_on_end();
} zoxd_system(scrollview_stick_system);

// a bar a handle slides along (a scrollbar, a slider), from it or its handle, 0 if neither
static inline entity slide_bar_of(ecs* world, entity e) {
    if (zox_valid(e) && zox_has(e, Dragable)) {
        e = zox_get_parent(world, e);
    }
    return zox_valid(e) && (zox_has(e, Scrollbar) || zox_has(e, HorizontalScrollbar) || zox_has(e, SliderLabel)) &&
        zox_has(e, Position2) ? e : 0;
}

// moves a bar's handle under a pointer's point, dragged by it (scrollbar_system scrolls the list to it, a slider's
//  slide_event_system sets its value)
//  - a ray's point is on its canvas3 (CanvasLink), a mouse's or finger's on the screen
static inline void slide_handle_to_pointer(ecs* world, entity pointer, entity bar, int2 point) {
    const entity handle = zox_get_child_by_id(world, bar, zox_id(Dragable));
    const entity device = zox_get_parent(world, pointer);
    const entity player = zox_valid(device) ? zox_get_parent(world, device) : 0;
    const entity canvas3 = zox_get_link(world, pointer, CanvasLink);
    CanvasViewport viewport = { .size = zox_valid(canvas3) ? zox_getv(canvas3, LayoutSize) : int2_zero, .aspect_ratio = 1 };
    if (!zox_valid(handle) || zox_getv(handle, Invisible) || !zox_valid(player) || (!zox_valid(canvas3) &&
        !get_canvas_viewport(world, zox_get_parent_by_id(world, bar, zox_id(Canvas)), &viewport))) {
        return;
    }
    const int4 bounds = get_element_pointer_bounds(world, &viewport, bar, zox_getv(bar, Position2), zox_getv(bar, LayoutSize));
    const int4 limits = zox_getv(handle, LayoutConstraints);
    int2 position = zox_getv(handle, LayoutPosition);
    if (zox_has(bar, HorizontalScrollbar) || zox_has(bar, SliderLabel)) {
        position.x = int_clamp(point.x - (bounds.x + bounds.y) / 2, limits.x, limits.y);
    } else {
        position.y = int_clamp(point.y - (bounds.z + bounds.w) / 2, limits.z, limits.w);
    }
    if (!int2_equals(position, zox_getv(handle, LayoutPosition))) {
        zox_setv(handle, LayoutPosition, position);
    }
    if (!zox_getv(handle, DraggableState)) {
        zox_set_link(world, handle, ZeviceLink, pointer);
        const byte mode = zox_getv(player, DeviceMode);
        set_element_dragged(world, player, handle, mode == zox_device_mode_touchscreen ? zox_drag_mode_finger : zox_drag_mode_mouse);
    }
}

// Pressing a scrollbar's track (not its handle), or a slider's panel, moves the handle under the pointer, then drags it
//  from there
//  - a ray (an XR hand's: no deltas to drag by, as a mouse's) holds its handle under it while held, pressed on the
//      track or the handle
void scrollbar_track_press_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZevicePointer);
    zox_sys_in(ZevicePointerPosition);
    zox_sys_in(Target);
    zox_sys_in(ClickingEntity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZevicePointer, click);
        zox_sys_i(ZevicePointerPosition, pointer);
        zox_sys_i(Target, target);
        zox_sys_i(ClickingEntity, clicking);
        const byte ray = zox_valid(zox_get_link(world, e, CanvasLink));
        const entity bar = ray && devices_get_pressed(click->value) ? slide_bar_of(world, clicking->value) :
            (devices_get_pressed_this_frame(click->value) && target->value == slide_bar_of(world, target->value) ?
                target->value : 0);
        if (bar) {
            slide_handle_to_pointer(world, e, bar, pointer->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(scrollbar_track_press_system);
