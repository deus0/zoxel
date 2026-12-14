// The overflow range is in scrollview pixels, before applying the list's current offset.
static void update_horizontal_scrollbar(ecs* world, entity scrollview, entity list,
    const entity* children, uint count, byte hidden)
{
    const entity bar = zox_get_child_by_id(world, scrollview, zox_id(HorizontalScrollbar));
    if (!zox_valid(bar)) {
        return;
    }
    const entity handle = zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle));
    if (!zox_valid(handle)) {
        return;
    }
    const int width = zox_getv(scrollview, LayoutSize).x;
    const int list_width = zox_getv(list, LayoutSize).x;
    const int centre = zox_getv(list, LayoutPosition).x +
        (int) (zox_getv(list, Anchor).x * width - width * 0.5f);
    const byte alignment = zox_getv(list, ListAlignment);
    const int margin = zox_getv(list, ListMargins).x;
    const byte has_offset = zox_has(list, ListScrollX);
    int left = -width / 2, right = left + width;
    for (uint i = 0; i < count; i++) {
        const entity row = children[i];
        if (!zox_has(row, LayoutSize) || zox_has(row, ListHidden)) {
            continue;
        }
        const int row_width = zox_getv(row, LayoutSize).x;
        int x = zox_getv(row, LayoutPosition).x;
        if (alignment == zox_alignment_left) {
            x = margin - list_width / 2 + row_width / 2;
        } else if (alignment == zox_alignment_right) {
            x = list_width / 2 - margin - row_width / 2;
        }
        if (zox_has(row, ListIndent) && alignment != zox_alignment_centre) {
            x += zox_getv(row, ListIndent) * (byte) (list_width / 12);
        }
        const int edge = centre + x - row_width / 2;
        left = int_min(left, edge);
        right = int_max(right, edge + row_width);
    }
    const int low = left + width / 2;
    const int high = right + width / 2 - width;
    const int range = high - low;
    const byte disabled = hidden || !range || width <= 1;
    zox_setv(bar, Invisible, disabled);
    zox_setv(handle, Invisible, disabled);
    const int offset = range ? (has_offset ? int_max(low, int_min(high, zox_getv(list, ListScrollX))) : low) : 0;
    if (!has_offset || zox_getv(list, ListScrollX) != offset) {
        zox_setv(list, ListScrollX, offset);
    }
    // the bars meet at the corner, neither overlaps the other
    const int vertical = scrollview_bar_size(world, scrollview, 0);
    int2 bar_size = zox_getv(bar, LayoutSize);
    if (bar_size.x != width - vertical) {
        bar_size.x = width - vertical;
        zox_setv(bar, LayoutSize, bar_size);
        zox_setv(bar, LayoutPosition, ((int2) { -vertical / 2, zox_getv(bar, LayoutPosition).y }));
        zox_add(bar, LayoutSizeDirty);
    }
    scrollview_fit_vertical_bar(world, scrollview, disabled ? 0 : bar_size.y);
    zox_setv(handle, SlideBounds, ((float2) { low, high }));
    const int length = range && bar_size.x > 1 ? int_max(1, (int) ((float) bar_size.x * width / (width + range))) : bar_size.x;
    layout_scrollbar_handle(world, handle, bar_size, length, range ? (offset - low) / (float) range : 0, 1);
    // the bar shows or hides: the viewport follows (its Invisible set above is deferred: use disabled)
    scrollview_fit_list_bars(world, scrollview, list, scrollview_bar_size(world, scrollview, 0),
        disabled ? 0 : bar_size.y);
}

static byte update_freeform_scrollbar(ecs* world, entity scrollview, entity list,
    const entity* children, uint count, byte hidden, byte horizontal)
{
    const entity bar = zox_get_child_by_id(world, scrollview, horizontal ? zox_id(HorizontalScrollbar) : zox_id(Scrollbar));
    const entity handle = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle)) : 0;
    if (!zox_valid(handle)) {
        return 1;
    }
    const int viewport = horizontal ? zox_getv(list, LayoutSize).x : zox_getv(list, LayoutSize).y;
    const int margin = zox_has(list, ListMargins) ?
        (horizontal ? zox_getv(list, ListMargins).x : zox_getv(list, ListMargins).y) : 0;
    int low = 0, high = 0;
    byte found = 0;
    for (uint i = 0; i < count; i++) {
        if (!zox_has(children[i], LayoutSize) || !zox_has(children[i], LayoutPosition)) {
            continue;
        }
        const int2 at = zox_getv(children[i], LayoutPosition);
        const int2 size = zox_getv(children[i], LayoutSize);
        const int position = horizontal ? at.x : at.y;
        const int half = (horizontal ? size.x : size.y) / 2;
        const int child_low = position - half, child_high = position + half;
        low = found ? int_min(low, child_low) : child_low;
        high = found ? int_max(high, child_high) : child_high;
        found = 1;
    }
    if (!found) {
        low = -viewport / 2;
        high = viewport / 2;
    }
    const int lower = horizontal ? low + viewport / 2 - margin : viewport / 2 - margin - high;
    const int upper = horizontal ? high - viewport / 2 + margin : -viewport / 2 + margin - low;
    const int range = int_max(0, upper - lower);
    const byte disabled = hidden || !range || viewport <= 1;
    zox_setv(bar, Invisible, disabled);
    zox_setv(handle, Invisible, disabled);
    const byte has_offset = horizontal ? zox_has(list, ListScrollX) : zox_has(list, ListScrollY);
    int current = lower;
    if (has_offset) {
        if (horizontal) {
            current = zox_getv(list, ListScrollX);
        } else {
            current = zox_getv(list, ListScrollY);
        }
    }
    const int offset = range ? int_max(lower, int_min(upper, current)) : 0;
    if (!has_offset || current != offset) {
        if (horizontal) {
            zox_setv(list, ListScrollX, offset);
        } else {
            zox_setv(list, ListScrollY, offset);
        }
    }
    zox_setv(handle, SlideBounds, ((float2) { lower, upper }));
    const int2 bar_size = zox_getv(bar, LayoutSize);
    const int bar_length = horizontal ? bar_size.x : bar_size.y;
    const int length = range ? int_max(1, (int) ((float) bar_length * viewport / (viewport + range))) : bar_length;
    layout_scrollbar_handle(world, handle, bar_size, length, range ? (offset - lower) / (float) range : 0, horizontal);
    return disabled;
}

static void update_freeform_scrollbars(ecs* world, entity scrollview, entity list,
    const entity* children, uint count, byte hidden)
{
    const byte vertical = update_freeform_scrollbar(world, scrollview, list, children, count, hidden, 0);
    const byte horizontal = update_freeform_scrollbar(world, scrollview, list, children, count, hidden, 1);
    const entity horizontal_bar = zox_get_child_by_id(world, scrollview, zox_id(HorizontalScrollbar));
    const int2 horizontal_size = zox_valid(horizontal_bar) ? zox_getv(horizontal_bar, LayoutSize) : int2_zero;
    const int bottom = horizontal ? 0 : horizontal_size.y;
    scrollview_fit_vertical_bar(world, scrollview, bottom);
    const int right = vertical ? 0 : zox_getv(zox_get_child_by_id(world, scrollview, zox_id(Scrollbar)), LayoutSize).x;
    if (zox_valid(horizontal_bar)) {
        int2 bar_size = zox_getv(horizontal_bar, LayoutSize);
        const int width = zox_getv(scrollview, LayoutSize).x - right;
        if (bar_size.x != width) {
            bar_size.x = width;
            zox_setv(horizontal_bar, LayoutSize, bar_size);
            zox_setv(horizontal_bar, LayoutPosition, ((int2) { -right / 2, zox_getv(horizontal_bar, LayoutPosition).y }));
            zox_add(horizontal_bar, LayoutSizeDirty);
        }
    }
    scrollview_fit_list_bars(world, scrollview, list, right, bottom);
}

// if outside list visible indexes, hide, otherwise show (all hidden while its scrollview is)
// This sets visibility of the list recursively
void list_render_dirty_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ListStart);
    zox_sys_in(ListVisible);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ListStart, start);
        zox_sys_i(ListVisible, visible);
        // a hidden scrollview hides its list (a window's tab not shown, ui/windows/ins/tabs.c)
        const entity scrollview = zox_get_link(world, e, ScrollviewLink);
        const byte hidden = zox_valid(scrollview) && zox_has(scrollview, Invisible) && zox_getv(scrollview, Invisible);
        const byte virtual = zox_has(e, VirtualList);
        entity children[layouts2_children_capacity + 1];
        const uint children_count = get_list_children_ordered(world, e, children, layouts2_children_capacity + virtual);
        if (zox_valid(scrollview)) {
            if (zox_has(e, ListPannable)) {
                // a pan view pans freely (fun/pan.c): no bars, nothing clamps its scroll to its contents
                for (int b = 0; b < 2; b++) {
                    const entity bar = zox_get_child_by_id(world, scrollview, b ? zox_id(HorizontalScrollbar) : zox_id(Scrollbar));
                    const entity handle = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle)) : 0;
                    if (zox_valid(bar) && !zox_getv(bar, Invisible)) {
                        zox_setv(bar, Invisible, 1);
                    }
                    if (zox_valid(handle) && !zox_getv(handle, Invisible)) {
                        zox_setv(handle, Invisible, 1);
                    }
                }
                // all of it shown, its Mask clips it (not rows by ListStart and ListVisible)
                for (uint k = 0; k < children_count; k++) {
                    set_children_render_disabled(world, children[k], hidden);
                }
                continue;
            } else if (zox_has(e, ListFreeform)) {
                update_freeform_scrollbars(world, scrollview, e, children, children_count, hidden);
            } else {
                update_horizontal_scrollbar(world, scrollview, e, children, children_count, hidden);
            }
        }
        if (virtual) {
            continue;
        }
        const int columns = zox_has(e, GridSize) ? int_max(1, zox_getv(e, GridSize).x) : 1;
        const uint first = start->value * columns;
        const uint end = (start->value + visible->value) * columns;
        for (uint k = 0; k < children_count; k++) {
            const byte is_visible = !hidden && k >= first && k < end;
            set_children_render_disabled(
                world,
                children[k],
                !is_visible);
        }
    }
    zox_sys_on_end();
} zoxd_system(list_render_dirty_system);
