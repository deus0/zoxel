static int2 datagrid_measure(uint length, byte label_font_size, byte2* cells_out) {
    byte2 cells_size = byte2_single(4);
    const uint rows = (length + cells_size.x - 1) / cells_size.x;
    if (rows > cells_size.y) {
        cells_size.y = rows > 255 ? 255 : (byte) rows;
    }
    if (cells_out) {
        *cells_out = cells_size;
    }
    const int2 icon_size = int2_single((default_icon_size / 4) * ui_scale);
    const int2 frame_size = int2_single((default_frame_size / 4) * ui_scale);
    (void) icon_size;
    return calculate_grid_size(cells_size, frame_size.x, byte2_single(2 * ui_scale), byte2_single(4 * ui_scale));
}

static void spawn_datagrid_cells(ecs* world, entity grid, entity character, const entity* datas, uint dlength,
    entity prefab_frame, entity prefab_icon, entity prefab_label, byte label_font_size, byte2 cells_size, entity icon_id)
{
    const int2 position = int2_zero;
    const int2 icon_size = int2_single((default_icon_size / 4) * ui_scale);
    const int2 frame_size = int2_single((default_frame_size / 4) * ui_scale);
    zox_setv(grid, GridSize, cells_size);
    zox_setv(grid, GridPadding, byte2_single(2 * ui_scale));
    zox_setv(grid, GridMargins, byte2_single(4 * ui_scale));
    const byte active_states = zox_has(prefab_frame, ActiveState);
    uint array_index = 0;
    for (int j = cells_size.y - 1; j >= 0; j--) {
        for (int i = 0; i < cells_size.x; i++) {
            const entity dat = datas[array_index];
            const entity3 spawn = spawn_frame(world, prefab_frame, prefab_icon, prefab_label, grid, position,
                frame_size, icon_size, label_font_size, array_index);
            const entity icon = spawn.y;
            const entity text = spawn.z;
            if (icon) {
                zox_add(icon, DataUI);
                zox_add(icon, NavigationElement);
                zox_add(icon, ClickOnPress);
                zox_add(icon, SlotUser);
                zox_add(icon, PickupDisabled);
                zox_add(icon, HoldToClick);
                zox_add(icon, DataDirty);
                zox_set_link(world, icon, DataLink, dat);
                if (icon_id) {
                    zox_add_id(icon, icon_id);
                }
            }
            if (text) {
                zox_add(text, DataUI);
                zox_add(text, SlotUser);
                zox_add(text, DataDirty);
                zox_set_link(world, text, DataLink, dat);
            }
            if (active_states && array_index == 0) {
                zox_setv(spawn.x, ActiveState, 1);
                zox_add(spawn.x, ActiveStateDirty);
            }
            array_index++;
            if (array_index >= dlength) {
                break;
            }
        }
        if (array_index >= dlength) {
            break;
        }
    }
    zox_add(grid, ListPositionDirty);
    zox_add(grid, ListPositionUpdate);
    (void) character;
}

static entity2 spawn_datagrid_page(ecs* world, entity parent, int2 size, entity character, const entity* datas,
    uint dlength, entity prefab_frame, entity prefab_icon, entity prefab_label, byte label_font_size, byte2 cells_size,
    entity icon_id)
{
    const entity2 page = spawn_grid_page(world, parent, size);
    spawn_datagrid_cells(world, page.y, character, datas, dlength, prefab_frame, prefab_icon, prefab_label,
        label_font_size, cells_size, icon_id);
    return page;
}

// NOTE: This just uses DataLink and no Slots
entity spawn_datagrid(
    ecs* world,
    entity prefab,
    entity prefab_frame,
    entity prefab_icon,
    entity prefab_label,
    byte label_font_size,
    entity canvas,
    entity character,
    entity data_id,
    entity icon_id,
    const char* header_label,
    color fill,
    color outline)
{
    if (!zox_valid(character)) {
        zox_loge("invalid character in [spawn_datagrid_slots]");
        return 0;
    }
    entity datas[layouts2_children_capacity];
    const uint dlength = zox_get_children_by_id(world, character, datas, layouts2_children_capacity, data_id);
    byte2 cells_size;
    const int2 size = datagrid_measure(dlength, label_font_size, &cells_size);
    const byte2 header_padding = { 10 * ui_scale, 4 * ui_scale };
    const entity3 spawned = spawn_window_grid(world, prefab, canvas, header_label, int2_zero, size, float2_half,
        8 * ui_scale, header_padding, on_closed_taskbar_window);
    spawn_datagrid_cells(world, spawned.z, character, datas, dlength, prefab_frame, prefab_icon, prefab_label,
        label_font_size, cells_size, icon_id);
    return spawned.x;
}

entity spawn_datagrid_tabs(ecs* world, entity prefab, entity prefab_frame, entity prefab_icon, entity prefab_label,
    byte label_font_size, entity canvas, entity character, const char* header, const char** names,
    const entity* first, uint first_count, const entity* second, uint second_count, entity icon_id, byte active)
{
    if (!zox_valid(character)) {
        return 0;
    }
    byte2 cells[2];
    const int2 first_size = datagrid_measure(first_count, label_font_size, &cells[0]);
    const int2 second_size = datagrid_measure(second_count, label_font_size, &cells[1]);
    const int2 size = { int_max(first_size.x, second_size.x), int_max(first_size.y, second_size.y) };
    const byte2 button_padding = { 6 * ui_scale, 3 * ui_scale };
    const int margin = 4 * ui_scale;
    const int strip_height = label_font_size + button_padding.y * 2 + margin * 2;
    const int2 window_size = { size.x, size.y + strip_height };
    const entity3 spawned = spawn_window(world, prefab, prefab_body, header, canvas, int2_zero, window_size,
        float2_half, 8 * ui_scale, (byte2) { 10 * ui_scale, 4 * ui_scale }, on_closed_taskbar_window);
    const entity window = spawned.x;
    const entity strip = spawn_uic(world, prefab_element_frame, spawned.z, (float2) { 0.5f, 1 },
        (int2) { 0, -strip_height / 2 }, (int2) { size.x, strip_height }, (int2) { size.x, strip_height },
        window_fill, window_outline);
    zox_set_unique_name(strip, "tabs");
    zox_add(strip, ActiveSingle);
    const entity pages = spawn_uic(world, prefab_element_frame, spawned.z, float2_half, (int2) { 0, -strip_height / 2 },
        size, size, (color) { 0, 0, 0, 0 }, (color) { 0, 0, 0, 0 });
    zox_set_unique_name(pages, "pages");
    entity2 views[2];
    views[0] = spawn_datagrid_page(world, pages, size, character, first, first_count, prefab_frame, prefab_icon,
        prefab_label, label_font_size, cells[0], icon_id);
    views[1] = spawn_datagrid_page(world, pages, size, character, second, second_count, prefab_frame, prefab_icon,
        prefab_label, label_font_size, cells[1], icon_id);
    int x = margin;
    for (byte t = 0; t < 2; t++) {
        const int width = (int) strlen(names[t]) * label_font_size + button_padding.x * 2;
        const entity2 button = spawn_button(world, prefab_button, strip, names[t], (int2) { x + width / 2, 0 },
            int2_zero, (float2) { 0, 0.5f }, zox_alignment_centre, label_font_size, button_padding,
            button_fill, button_outline, button_font_fill, button_font_outline);
        zox_add(button.x, TabButton);
        zox_setv(button.x, ClickEvent, &on_click_window_tab);
        zox_set(button.x, Target, { views[t].x });
        zox_setv(button.x, ChildIndex, t);
        zox_set(button.x, ActiveColor, { button_outline_active });
        zox_set(button.x, ActiveState, { t == active });
        if (t == active) {
            zox_add(button.x, ActiveStateDirty);
            zox_set_link(world, window, ScrollviewLink, views[t].x);
        } else {
            zox_setv(views[t].x, Invisible, 1);
        }
        x += width + margin;
    }
    window_tabs_show_delayed(world, strip);
    return window;
}
