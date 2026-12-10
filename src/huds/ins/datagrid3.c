static entity spawn_datagrid_slot_cell_sized(ecs* world, entity grid, entity prefab_frame, entity prefab_icon,
    int2 frame_size, int2 icon_size, byte label_font_size, int2 position, entity frame_id, entity icon_id,
    entity slot, int index, byte active_states, byte selected, byte silent_hold, ClickEvent on_click)
{
    const entity dat = zox_get_link(world, slot, DataLink);
    const entity3 spawn = spawn_frame(world, prefab_frame, prefab_icon, prefab_label2, grid, position, frame_size,
        icon_size, label_font_size, index);
    const entity frame = spawn.x;
    const entity icon = spawn.y;
    const entity text = spawn.z;
    if (frame) {
        if (zox_valid(frame_id)) {
            zox_add_id(frame, frame_id);
        }
        zox_setv(frame, ChildIndex, index);
    }
    if (icon) {
        zox_add(icon, DataUI);
        zox_setv(icon, ClickEvent, on_click.value);
        zox_add(icon, NavigationElement);
        zox_add(icon, ClickOnPress);
        zox_add(icon, HoldToClick);
        if (silent_hold) {
            zox_add(icon, SilentHold);
        }
        if (zox_has(slot, ClickOnTap) || zox_has(zox_get_parent(world, slot), ClickOnTap)) {
            zox_add(icon, ClickOnTap);
        }
        zox_add(icon, SlotUser);
        zox_add(icon, DataDirty);
        zox_set_link(world, icon, DataLink, dat);
        zox_link(world, icon, SlotLink, slot);
        zox_link(world, slot, ElementLinks, icon);
        if (icon_id) {
            zox_add_id(icon, icon_id);
        }
    }
    if (text) {
        zox_add(text, DataUI);
        zox_add(text, SlotUser);
        zox_add(text, DataDirty);
        zox_link(world, text, SlotLink, slot);
    }
    if (active_states && index == selected) {
        zox_setv(frame, ActiveState, 1);
        zox_add(frame, ActiveStateDirty);
    }
    return frame;
}

entity spawn_datagrid_slot_cell(ecs* world, entity grid, entity prefab_frame, entity prefab_icon, byte label_font_size,
    int2 position, entity frame_id, entity icon_id, entity slot, int index, byte active_states, byte selected, byte silent_hold,
    ClickEvent on_click)
{
    return spawn_datagrid_slot_cell_sized(world, grid, prefab_frame, prefab_icon,
        int2_single((default_frame_size / 4) * ui_scale), int2_single((default_icon_size / 4) * ui_scale),
        label_font_size, position, frame_id, icon_id, slot, index, active_states, selected, silent_hold, on_click);
}

void spawn_datagrid_slots2_cells(
    ecs* world,
    entity grid,
    byte2 cells_size,
    entity prefab_frame,
    entity prefab_icon,
    int frame_size,
    int icon_size,
    byte label_font_size,
    int2 position,
    entity frame_id,
    entity icon_id,
    entity* slots,
    uint slots_length,
    byte selected,
    byte use_child_indexes,
    ClickEvent on_click,
    const int* cell_indices)
{
    const byte2 grid_padding = byte2_single(2 * ui_scale);
    const byte2 grid_margins = byte2_single(4 * ui_scale);
    zox_setv(grid, GridSize, cells_size);
    zox_setv(grid, GridPadding, grid_padding);
    zox_setv(grid, GridMargins, grid_margins);
    const byte active_states = zox_has(prefab_frame, ActiveState);
    if (active_states && selected >= slots_length) {
        selected = slots_length - 1;
    }
    uint array_index = 0;
    for (int j = cells_size.y - 1; j >= 0; j--) {
        for (int i = 0; i < cells_size.x; i++) {
            entity slot = use_child_indexes ? get_child_at_index(world, slots, slots_length, array_index) : slots[array_index];
            if (!zox_valid(slot)) {
                zox_loge("[spawn_datagrid] Invalid Slot [%i]", array_index);
                array_index++;
                if (array_index >= slots_length) {
                    break;
                }
                continue;
            }
            spawn_datagrid_slot_cell_sized(world, grid, prefab_frame, prefab_icon, int2_single(frame_size),
                int2_single(icon_size), label_font_size, position, frame_id, icon_id, slot,
                cell_indices ? cell_indices[array_index] : array_index, active_states, selected, 0, on_click);
            array_index++;
            if (array_index >= slots_length) {
                break;
            }
        }
        if (array_index >= slots_length) {
            break;
        }
    }
}

// NOTE: Using Slots for linking UIs to Data
entity spawn_datagrid_slots2(
    ecs* world,
    entity prefab,
    entity prefab_frame,
    entity prefab_icon,
    entity prefab_label,
    byte label_font_size,
    entity canvas,
    entity character,
    byte2 cells_size,
    const char* header_label,
    color fill,
    color outline,
    float2 position_anchor,
    int2 position,
    entity frame_id,
    entity icon_id,
    entity* slots,
    uint slots_length,
    byte selected,
    byte use_child_indexes,
    ClickEvent on_click)
{
    if (!slots_length) {
        return 0;
    }
    if (!zox_valid(character)) {
        zox_loge("invalid character in [spawn_datagrid_slots]");
        return 0;
    }
    // TODO: Calculate Grid Rows/Height based on slots length
    byte2 grid_padding = byte2_single(2 * ui_scale);
    byte2 grid_margins = byte2_single(4 * ui_scale);
    int icon_size = (default_icon_size / 4) * ui_scale;
    int frame_size = (default_frame_size / 4) * ui_scale;
    // Keep single-row bars usable on a narrow canvas at the current UI scale.
    if (cells_size.y == 1 && cells_size.x && zox_has(canvas, LayoutSize) && !zox_huds3D) {
        const int available = zox_getv(canvas, LayoutSize).x - 2 * grid_margins.x -
            (cells_size.x - 1) * grid_padding.x;
        const int fit = int_max(1, available / cells_size.x);
        if (fit < frame_size) {
            frame_size = fit;
            icon_size = int_max(1, frame_size * default_icon_size / default_frame_size);
        }
    }
    int2 size = calculate_grid_size(
        cells_size,
        frame_size,
        grid_padding,
        grid_margins);
    byte active_states = zox_has(prefab_frame, ActiveState);
    // byte selected = 0;
    if (active_states) {
        if (selected >= slots_length) {
            zox_logw("selected [%i] out of bounds [%i]",
                selected,
                slots_length);
            selected = slots_length - 1;
        }
    }
    // Spawns Window here!!
    byte header_font_size = 8 * ui_scale;
    byte2 header_padding = (byte2) {
        10 * ui_scale,
        4 * ui_scale
    };
    entity3 e3 = spawn_window_grid(world, prefab, canvas, header_label, position, size, position_anchor,
        header_font_size, header_padding, on_closed_taskbar_window);
    entity e = e3.x;
    entity grid = e3.z;
    spawn_datagrid_slots2_cells(world, grid, cells_size, prefab_frame, prefab_icon, frame_size, icon_size, label_font_size, position, frame_id,
        icon_id, slots, slots_length, selected, use_child_indexes, on_click, NULL);
    return e;
}

entity spawn_datagrid_slots(
    ecs* world,
    entity prefab,
    entity prefab_frame,
    entity prefab_icon,
    entity prefab_label,
    byte label_font_size,
    entity canvas,
    entity character,
    entity slots_manager,
    byte2 cells_size,
    const char* header_label,
    color fill,
    color outline,
    float2 position_anchor,
    int2 position,
    entity frame_id,
    entity icon_id,
    byte selected,
    ClickEvent on_click)
{
    // Get our Slots
    entity slots[layouts2_children_capacity];
    uint slots_length = zox_get_children_by_id(
        world,
        slots_manager,
        slots,
        layouts2_children_capacity,
        zox_id(Slot));
    return spawn_datagrid_slots2(
        world,
        prefab,
        prefab_frame,
        prefab_icon,
        prefab_label,
        label_font_size,
        canvas,
        character,
        cells_size,
        header_label,
        fill,
        outline,
        position_anchor,
        position,
        frame_id,
        icon_id,
        slots,
        slots_length,
        selected,
        1,
        on_click);
}
