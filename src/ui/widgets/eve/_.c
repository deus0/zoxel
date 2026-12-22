#include "item_list.c"
#include "menubar.c"
#include "toggle_group.c"

static void zox_events_widgets(ecs* world) {
    zox_on_add(item_list_pointer_event, [none] inputs.ZevicePointer, [none] core.Target, [none] core.Dirty);
    zox_on_add(menu_item_layout_event, [none] widgets.ItemListTick, [none] core.Dirty);
    zox_on_add(item_list_item_event, [none] widgets.ItemListItem, [none] core.Dirty);
    zox_on_add(dropdown_selected_event, [none] widgets.Dropdown, [none] core.Dirty);
    zox_on_add(menu_item_click_event, [none] widgets.ItemListItem, [none] interactions.Click);
    zox_on_add(menubar_layout_event, [none] widgets.Menu, [none] core.Dirty);
    zox_on_add(menubar_select_event, [none] widgets.Menu, [none] interactions.TriggerSelect);
    zox_on_add(toggle_group_event, [in] interactions.ActiveState, [none] widgets.ToggleGroup,
        [none] interactions.ActiveStateDirty);
}
