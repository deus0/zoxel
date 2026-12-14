// a window that docks by its header (an editor's): dragged to a canvas's edge it docks there (ui/docks); game
//  windows float, they don't link it
static inline void window_dockable(ecs* world, entity window, entity header) {
    if (zox_valid(window) && zox_valid(header)) {
        zox_link(world, window, DockDragLink, header);
    }
}

// a window with nothing else to select (a mug shot, a render): its close button is selectable, so a navigator lands
//  on it (A closes it) rather than on nothing
static inline void window_close_navigable(ecs* world, entity window) {
    const entity close = zox_get_child_by_id_recursive(world, window, zox_id(CloseButton));
    if (zox_valid(close)) {
        zox_add(close, NavigationElement);
    }
}

void raycaster_select_window_children(ecs *world, entity e, entity window) {
    iter it2 = zox_children(world, e);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
            if (!zox_valid(e2)) {
                continue;
            }
            raycaster_select_window_children(
                world,
                e2,
                window);
        }
    }
    entity devices[zox_children_capacity];
    uint length = zox_get_children_by_id(
        world,
        e,
        devices,
        zox_children_capacity,
        zox_id(Device));
    for (uint j = 0; j < length; j++) {
        entity e2 = devices[j];
        if (!e2) {
            continue;
        }
        raycaster_select_window_children(
            world,
            e2,
            window);
    }
}

void button_event_close_window(ecs* world, ClickEventData event) {
    const entity header = zox_get_parent(world, event.clicked);
    const entity window = zox_get_parent(world, header);
    dock_close(world, zox_get_parent(world, window), window);
}
#include "tabs.c"
