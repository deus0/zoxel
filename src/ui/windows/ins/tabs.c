// A window of tabs: a strip of tab buttons over its body, a list for each tab (a scrollview each, spawned with the
//  window), one shown at a time; picking a tab hides the others, nothing respawns (tst options_tabs)
//  - body > strip, pages > a scrollview per tab: pages fills the body under the strip, the shown tab fills pages (sys/
//    layout.c window_tab_pages_fit), a resized window keeps them under the strip (tst options_resize)
//  - its tab buttons (TabButton) target their tab's scrollview (Target), the strip is ActiveSingle: the picked one's
//    active outline, the last one's off (interaction/sys/link.c)
//  - hidden: Invisible down its scrollview, unseen and not raycast or navigated to (todo: a tag)
//  - the window links the shown tab's scrollview (ScrollviewLink), as a window list links its one
//  - the strip's ClickEvent, if set, is called with the tab picked (its ChildIndex): its owner remembers it

// a scrollview shown or hidden: all of it, its list's elements as its scroll shows them (ListStart, ListVisible)
static inline void window_tab_view_show(ecs* world, entity scrollview, byte shown) {
    set_children_render_disabled(world, scrollview, !shown);
    zox_set(scrollview, Invisible, { !shown });    // its list hides with it (list_render_dirty_system)
    const entity list = zox_get_link(world, scrollview, ListUILink);
    // its scrollbar, shown with it if its list scrolls
    const entity scrollbar = zox_get_child_by_id(world, scrollview, zox_id(Scrollbar));
    const entity handle = get_scrollview_handle(world, scrollview);
    const byte scrolls = zox_valid(list) && zox_has(list, ListVisible) &&
        (int) zox_get_children_count(world, list) > zox_getv(list, ListVisible);
    if (zox_valid(scrollbar)) {
        zox_set(scrollbar, Invisible, { !shown || !scrolls });
    }
    if (zox_valid(handle)) {
        zox_set(handle, Invisible, { !shown || !scrolls });
    }
    if (!shown || !zox_valid(list) || !zox_has(list, ListStart) || !zox_has(list, ListVisible)) {
        return;
    }
    zox_add(list, ListPositionDirty);
    const int start = zox_getv(list, ListStart), visible = zox_getv(list, ListVisible);
    entity children[layouts2_children_capacity];
    const uint count = get_list_children_ordered(world, list, children, layouts2_children_capacity);
    const int columns = zox_has(list, GridSize) ? int_max(1, zox_getv(list, GridSize).x) : 1;
    const uint first = start * columns, end = (start + visible) * columns;
    for (uint k = 0; k < count; k++) {
        set_children_render_disabled(world, children[k], !(k >= first && k < end));
    }
}

// shows the tab's scrollview, hides the strip's others, the window linking it
static inline void window_tabs_show(ecs* world, entity strip, entity tab) {
    const entity window = zox_get_parent(world, zox_get_parent(world, strip));
    iter it = zox_children(world, strip);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity button = it.entities[i];
            if (!zox_has(button, TabButton)) {
                continue;
            }
            const entity view = zox_getv(button, Target);
            if (zox_valid(view)) {
                window_tab_view_show(world, view, button == tab);
            }
            if (button == tab && zox_valid(window) && zox_valid(view)) {
                zox_set_link(world, window, ScrollviewLink, view);
                zox_add(window, Dirty);     // laid out again: it fits pages (resized while it was hidden)
            }
        }
    }
}

// a tab button clicked: its tab shown, it the strip's active one, the strip's owner told
void on_click_window_tab(ecs* world, const ClickEventData event) {
    const entity tab = event.clicked;
    const entity strip = zox_get_parent(world, tab);
    if (!zox_valid(strip)) {
        return;
    }
    window_tabs_show(world, strip, tab);
    zox_setv(tab, ActiveState, 1);
    zox_add(tab, ActiveStateDirty);
    if (zox_has(strip, ClickEvent) && zox_getv(strip, ClickEvent)) {
        void (*on_tab)(ecs*, ClickEventData) = zox_getv(strip, ClickEvent);
        on_tab(world, event);
    }
}

entity get_window_tab(ecs* world, entity window, int index) {
    iter children = zox_children(world, window);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (zox_has(child, TabButton) && zox_getv(child, ChildIndex) == index) {
                return child;
            }
            const entity found = get_window_tab(world, child, index);
            if (zox_valid(found)) {
                return found;
            }
        }
    }
    return 0;
}

// a window's tabs a frame on: spawned in a click (a system's, deferred), its scrollviews' children weren't there to
//  hide yet
void window_tabs_show_delayed(ecs* world, entity strip) {
    if (!zox_valid(strip)) {
        return;
    }
    // its active tab (ActiveState: the strip's ActiveLink may not be set yet)
    iter it = zox_children(world, strip);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity button = it.entities[i];
            if (zox_has(button, TabButton) && zox_getv(button, ActiveState)) {
                window_tabs_show(world, strip, button);
                return;
            }
        }
    }
}

// a window's tab strip along the top of its body, a button a tab spread across it (fun/tabs.c), each its tab's view
//  - its buttons' texts fit their share of it (TextFit, at most full): as the window resizes the strip spans its body
//    and they spread again (sys/layout.c window_tabs_fit)
//  - views: each tab's scrollview, the active one the window's, the others hidden; on_tab: the strip's ClickEvent
entity spawn_window_tab_strip(ecs* world, entity window, entity body, int width, int height, byte count,
    const char** names, const entity* views, byte full, byte active, ClickEvent on_tab)
{
    const byte2 padding = window_tab_padding;
    const int2 strip_size = { width, height };
    const entity strip = spawn_uic(world, prefab_element_frame, body, (float2) { 0.5f, 1 },
        (int2) { 0, -height / 2 }, strip_size, strip_size, style_fill(world, zox_id(Window)), style_outline(world, zox_id(Window)));
    zox_set_unique_name(strip, "tabs");
    zox_add(strip, ActiveSingle);
    zox_set(strip, ClickEvent, { on_tab.value });
    int characters[window_tabs_max], centres[window_tabs_max], widths[window_tabs_max];
    count = count < window_tabs_max ? count : window_tabs_max;
    for (byte t = 0; t < count; t++) {
        characters[t] = strlen(names[t]);
    }
    const byte font = window_tabs_spread(width, count, characters, full, padding, centres, widths);
    for (byte t = 0; t < count; t++) {
        const entity2 button = spawn_button(world, prefab_button, strip, names[t], (int2) { centres[t], 0 },
            int2_zero, (float2) { 0, 0.5f }, zox_alignment_centre, font, padding, style_fill(world, zox_id(Button)),
            style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
        zox_add(button.y, TextFit);
        zox_add(button.y, TextFitParent);
        zox_setv(button.y, TextFitFontSize, full);
        zox_setv(button.y, TextFitWidth, widths[t]);
        zox_add(button.x, TabButton);
        zox_setv(button.x, ClickEvent, &on_click_window_tab);
        zox_set(button.x, Target, { views[t] });
        zox_setv(button.x, ChildIndex, t);
        zox_set(button.x, ActiveColor, { style_active(world, zox_id(Button)) });
        zox_set(button.x, ActiveState, { t == active });
        if (t == active) {
            zox_add(button.x, ActiveStateDirty);
            zox_set_link(world, window, ScrollviewLink, views[t]);
        } else {
            zox_setv(views[t], Invisible, 1);
        }
    }
    return strip;
}

// a tab strip's height: its font spread in a width, its buttons' padding and its margins
int window_tab_strip_height(int width, byte count, const char** names, byte full) {
    int characters[window_tabs_max], centres[window_tabs_max], widths[window_tabs_max];
    count = count < window_tabs_max ? count : window_tabs_max;
    for (byte t = 0; t < count; t++) {
        characters[t] = strlen(names[t]);
    }
    const byte font = window_tabs_spread(width, count, characters, full, window_tab_padding, centres, widths);
    return font + window_tab_padding.y * 2 + window_tabs_margin * 2;
}

// Returns the window, its tab strip; each tab's spawned elements in tab_spawned[tab] (as spawn_window_list's)
//  - tabs: tab_names, their elements and counts; active: the tab shown first; on_tab: the strip's ClickEvent (or 0)
//  - sized to its biggest tab: every tab's list at the same place, under the strip
entity2 spawn_window_tabs(
    ecs* world,
    entity prefab,
    entity canvas,
    const char* header,
    byte header_font_size,
    byte list_font_size,
    ClickEvent close_event,
    byte alignment,
    float2 position_anchor,
    byte2 padding,
    byte tabs_count,
    const char** tab_names,
    SpawnListElement** tab_elements,
    const byte* tab_counts,
    byte visible_count,
    byte active,
    ClickEvent on_tab,
    entity** tab_spawned)
{
    if (!zox_valid(canvas) || !tabs_count) {
        zox_loge("Invalid canvas or no tabs in [spawn_window_tabs]");
        return (entity2) { 0, 0 };
    }
    const byte2 header_padding = (byte2) { 10 * ui_scale, 4 * ui_scale };
    const byte scrollbar_width = window_list_bar_width * ui_scale;     // drawn, the view scales it
    // each tab's list, and the biggest
    SpawnList lists[tabs_count];
    int2 list_sizes[tabs_count], scrollview_sizes[tabs_count];
    byte scrollbars[tabs_count];
    int2 size = int2_zero;
    // the most a list may be high: the canvas less its header, the strip (at its biggest) and a margin each side; fewer
    //  rows shown if over (its rows scroll): at a big ui scale the window left the canvas (tst ui_layout)
    const int max_list_height = zox_getv(canvas, LayoutSize).y - 4 * (int) (4 * ui_scale) -
        calculate_header_size(strlen(header), header_font_size, header_padding).y -
        (list_font_size + 2 * (int) (3 * ui_scale) + 2 * (int) (4 * ui_scale));
    for (byte t = 0; t < tabs_count; t++) {
        byte visible = int_min(visible_count, int_max(1, tab_counts[t]));
        int2 tab_size;
        for (;;) {
            lists[t] = window_list_data(world, tab_elements[t], tab_counts[t], visible, list_font_size, padding);
            window_list_fit(world, canvas, header, &header_font_size, header_padding, &lists[t], 0, scrollbar_width,
                &list_sizes[t], &scrollview_sizes[t], &scrollbars[t], &tab_size);
            if (visible <= 1 || list_sizes[t].y <= max_list_height) {
                break;
            }
            visible--;
        }
        size.x = int_max(size.x, tab_size.x);
        size.y = int_max(size.y, tab_size.y);
    }
    // the strip: the tabs fit its width, their font smaller if not
    const int strip_height = window_tab_strip_height(size.x, tabs_count, tab_names, list_font_size);
    size.y += strip_height;
    const entity3 e3 = spawn_window(world, prefab, prefab_body, header, canvas, int2_zero, size, position_anchor,
        header_font_size, header_padding, close_event.value);
    const entity window = e3.x;
    const entity body = e3.z;
    // the tabs' pages under it, their scrollviews in it
    const int2 pages_size = { size.x, size.y - strip_height };
    const entity pages = spawn_uic(world, prefab_element_frame, body, float2_half, (int2) { 0, -strip_height / 2 },
        pages_size, pages_size, (color) { 0, 0, 0, 0 }, (color) { 0, 0, 0, 0 });
    zox_set_unique_name(pages, "pages");
    // each tab's list, top aligned in pages
    entity views[tabs_count];
    for (byte t = 0; t < tabs_count; t++) {
        const int2 at = { 0, pages_size.y / 2 - scrollview_sizes[t].y / 2 };
        views[t] = spawn_window_list_view(world, canvas, pages, at, lists[t], list_sizes[t],
            scrollview_sizes[t], scrollbars[t], window_list_bar_width, alignment, tab_spawned ? tab_spawned[t] : NULL).x;
    }
    const entity strip = spawn_window_tab_strip(world, window, body, size.x, strip_height, tabs_count, tab_names, views,
        list_font_size, active, on_tab);
    // the others hidden through, once they're there
    delay_event(world, &window_tabs_show_delayed, strip, 0);
    return (entity2) { window, strip };
}
