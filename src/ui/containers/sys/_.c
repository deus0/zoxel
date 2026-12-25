#include "icon.c"
#include "label.c"
#include "state.c"
#include "click.c"
#include "frame.c"

void zox_systems_ui_containers(ecs* world) {
    zox_on_add(
        data_ui_click_event,
        [none] interactions.Click,
        [none] slots.SlotUser,
        [none] ui_containers.DataUI,
    );
    zox_on_add(data_frame_event, [none] slots.DataUpdate, [none] widgets.Icon, [none] ui_containers.DataUI);
    zox_system(
        data_icon_system,
        zoxp_update,
        [none] slots.SlotUser,
        [none] widgets.Icon
    );
    zox_system(
        data_icon_update_system,
        zoxp_update,
        [none] widgets.Icon,
        [none] ui_containers.DataUI,
        [none] slots.DataUpdate,
    );
    zox_system(
        data_dirty_system,
        zoxp_remove,
        [none] slots.DataDirty,
    );
    zox_system(
        data_update_system,
        zoxp_remove,
        [none] slots.DataUpdate,
    );
    zox_system(
        slot_ui_update_system,
        zoxp_remove,
        [none] slots.SlotUser,
    );
    zox_system(
        data_ui_update_system,
        zoxp_remove,
        [none] ui_containers.DataUI,
    );
}
