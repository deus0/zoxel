// A pan view: a freeform list (ListFreeform) whose contents pan and zoom, i.e. a nodegraph's nodes, a map
//  - right drag pans (its ListScrollX / ListScrollY, which the layout already offsets its children by)
//  - the wheel zooms about the pointer in steps (pan_zooms): positions, sizes, lines and fitted texts all scale
//  - spawn its contents at their zoom 1 places, then pan_view_apply: each keeps its zoom 1 place the first time it's
//      placed (PanBase, PanFontSize), then is placed at the list's zoom
//  - texts zoom only with TextFit (their font refits to TextFitFontSize and TextFitWidth, glyphs respawned)
//  - PanFixedSize: only its place zooms, its size and insides stay readable (a menu over the view)
#define pan_zooms_count 7
const float pan_zooms[pan_zooms_count] = { 0.25f, 0.5f, 0.75f, 1, 1.5f, 2, 3 };

void make_list_pannable(ecs* world, entity list) {
    zox_add(list, ListFreeform);
    zox_add(list, ListPannable);
    zox_setv(list, ListZoom, 1);
    zox_setv(list, ListScrollX, 0);
    zox_setv(list, ListScrollY, 0);
    zox_setv(list, PanMenuPoint, int2_zero);
    zox_setv(list, Clicker, 0);
}

static inline int pan_scale(int value, float zoom) {
    return (int) roundf(value * zoom);
}

// its zoom 1 place: kept the first time it's placed, as it was spawned (returned too: in a system the set waits)
static byte pan_view_base(ecs* world, entity e, int4* base) {
    if (zox_has(e, PanBase)) {
        *base = zox_getv(e, PanBase);
        return 1;
    }
    if (zox_has(e, LayoutLinePoints)) {
        const LayoutLinePoints* line = zox_get(e, LayoutLinePoints);
        *base = (int4) { line->start.x, line->start.y, line->end.x, line->end.y };
    } else if (zox_has(e, LayoutPosition)) {
        const int2 position = zox_getv(e, LayoutPosition);
        const int2 size = zox_has(e, LayoutSize) ? zox_getv(e, LayoutSize) : int2_zero;
        *base = (int4) { position.x, position.y, size.x, size.y };
    } else {
        return 0;
    }
    zox_setv(e, PanBase, *base);
    return 1;
}

static void pan_view_place(ecs* world, entity e, float zoom) {
    if (zox_has(e, PanGridPeriod)) {
        return;
    }
    int4 base;
    if (pan_view_base(world, e, &base)) {
        if (zox_has(e, LayoutLinePoints)) {
            LayoutLinePoints* line = zox_getm(e, LayoutLinePoints);
            line->start = (int2) { pan_scale(base.x, zoom), pan_scale(base.y, zoom) };
            line->end = (int2) { pan_scale(base.z, zoom), pan_scale(base.w, zoom) };
        } else {
            zox_setv(e, LayoutPosition, ((int2) { pan_scale(base.x, zoom), pan_scale(base.y, zoom) }));
            if (zox_has(e, PanFixedSize)) {
                return;
            }
            if (zox_has(e, LayoutSize) && base.z && base.w) {
                const int2 size = { int_max(1, pan_scale(base.z, zoom)), int_max(1, pan_scale(base.w, zoom)) };
                if (!int2_equals(size, zox_getv(e, LayoutSize))) {
                    zox_setv(e, LayoutSize, size);
                    zox_add(e, LayoutSizeDirty);
                }
            }
        }
    }
    if (zox_has(e, TextFit)) {
        int2 font;
        if (zox_has(e, PanFontSize)) {
            font = zox_getv(e, PanFontSize);
        } else {
            font = (int2) { zox_getv(e, TextFitFontSize), zox_getv(e, TextFitWidth) };
            zox_setv(e, PanFontSize, font);
        }
        zox_setv(e, TextFitFontSize, int_max(1, pan_scale(font.x, zoom)));
        zox_setv(e, TextFitWidth, pan_scale(font.y, zoom));
    }
    entity children[64];
    const uint count = zox_get_children(world, e, children, 64);
    for (uint i = 0; i < count; i++) {
        if (!zox_has(children[i], Glyph)) {
            pan_view_place(world, children[i], zoom);
        }
    }
}

// places e's contents at zoom from their zoom 1 places (a pan view's zoom, a ScaleToFit's size)
//  - collected first: placing adds PanBase, which can't happen inside a children iteration
void pan_view_place_children(ecs* world, entity e, float zoom) {
    entity_array_d* children = create_entity_array_d(initial_dynamic_array_size);
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            entity_array_d_add(children, it.entities[i]);
        }
    }
    for (size_t i = 0; i < children->size; i++) {
        pan_view_place(world, children->data[i], zoom);
    }
    dispose_entity_array_d(children);
}

// its contents scale to fit it from now, made for size (its size as they spawn: passed, a spawn's set can wait)
void scale_to_fit_add(ecs* world, entity e, int2 size) {
    zox_add(e, ScaleToFit);
    zox_setv(e, PanBase, ((int4) { 0, 0, size.x, size.y }));
}

static void pan_view_apply_zoom(ecs* world, entity list, float zoom) {
    pan_view_place_children(world, list, zoom);
    zox_add(list, ListPositionDirty);
}

// places the list's contents at its zoom (call it after adding to it), its scroll applied by the layout
void pan_view_apply(ecs* world, entity list) {
    pan_view_apply_zoom(world, list, zox_getv(list, ListZoom));
}

// a point in the list (pixels from its middle) at zoom 1, where a child spawned there sits
int2 pan_view_point(ecs* world, entity list, int2 local) {
    const float zoom = zox_getv(list, ListZoom);
    return (int2) { (int) roundf((local.x + zox_getv(list, ListScrollX)) / zoom),
        (int) roundf((local.y - zox_getv(list, ListScrollY)) / zoom) };
}

// moves the contents by delta pixels (pointer space, y up)
void pan_view_pan(ecs* world, entity list, int2 delta) {
    zox_setv(list, ListScrollX, zox_getv(list, ListScrollX) - delta.x);
    zox_setv(list, ListScrollY, zox_getv(list, ListScrollY) + delta.y);
    zox_add(list, ListPositionDirty);
}

// zooms steps along pan_zooms, keeping the point at local (pixels from the list's middle) still; 1 if it zoomed
byte pan_view_zoom(ecs* world, entity list, int steps, int2 local) {
    const float zoom = zox_getv(list, ListZoom);
    int index = 0;
    for (int i = 1; i < pan_zooms_count; i++) {
        if (fabsf(pan_zooms[i] - zoom) < fabsf(pan_zooms[index] - zoom)) {
            index = i;
        }
    }
    const float next = pan_zooms[int_clamp(index + steps, 0, pan_zooms_count - 1)];
    if (next == zoom) {
        return 0;
    }
    // a child at base b is drawn at b * zoom - scroll_x (x), b * zoom + scroll_y (y): the point under local stays
    const float base_x = (local.x + zox_getv(list, ListScrollX)) / zoom;
    const float base_y = (local.y - zox_getv(list, ListScrollY)) / zoom;
    zox_setv(list, ListScrollX, (int) roundf(base_x * next - local.x));
    zox_setv(list, ListScrollY, (int) roundf(local.y - base_y * next));
    zox_setv(list, ListZoom, next);
    pan_view_apply_zoom(world, list, next);     // next, not ListZoom: in a system the set waits
    return 1;
}

// zooms to the largest step no more than zoom (i.e. one that fits its contents), about its middle
void pan_view_set_zoom(ecs* world, entity list, float zoom) {
    int index = 0;
    while (index + 1 < pan_zooms_count && pan_zooms[index + 1] <= zoom) {
        index++;
    }
    const float now = zox_getv(list, ListZoom);
    int at = 0;
    for (int i = 1; i < pan_zooms_count; i++) {
        if (fabsf(pan_zooms[i] - now) < fabsf(pan_zooms[at] - now)) {
            at = i;
        }
    }
    pan_view_zoom(world, list, index - at, int2_zero);
}

// the pan view e is in (itself or its nearest ancestor), 0 if none
entity get_pan_view(ecs* world, entity e) {
    for (int depth = 0; zox_valid(e) && depth < 32; depth++, e = zox_get_parent(world, e)) {
        if (zox_has(e, ListPannable)) {
            return e;
        }
    }
    return 0;
}

// a gamepad on the pan view its selection is in: a stick moves the view (as a camera: right shows what's to the
//  right), zoom steps in or out about its middle; 1 if it was in one
#define pan_view_stick_speed 600
byte pan_view_stick(ecs* world, entity selected, float2 stick, int zoom, float delta_time) {
    const entity list = get_pan_view(world, selected);
    if (!list) {
        return 0;
    }
    const int2 moved = { (int) roundf(-stick.x * pan_view_stick_speed * delta_time),
        (int) roundf(-stick.y * pan_view_stick_speed * delta_time) };
    if (moved.x || moved.y) {
        pan_view_pan(world, list, moved);
    }
    if (zoom) {
        pan_view_zoom(world, list, zoom, int2_zero);
    }
    return 1;
}
