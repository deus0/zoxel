// The player's pals on screen: their window off the taskbar, the key that calls them, and /pal
#include "com.c"

entity spawn_player_menu_pal_viewer(ecs* world, entity player);

#include "text.c"
#include "portrait.c"
#include "window.c"
#include "viewer.c"
#include "refresh.c"
#include "overlay.c"
#include "tooltip.c"
#include "call.c"
#include "command.c"

void import_pals_ui(ecs* world) {
    zox_module(pals_ui);
    zox_components_pals_ui(world);
    zox_system(pal_icon_tooltip_system, zoxp_update, [in] interactions.SelectState, [none] widgets.Icon, [none] ui_containers.DataUI);
    zox_system_1(pals_window_system, zoxp_spawn, [none] pals_ui.PalsWindow);
    zox_system(pal_overlay_system, zoxp_update, [none] widgets.Icon, [none] ui_containers.DataUI);
    zox_system_1(pals_call_system, zoxp_spawn, [in] inputs.ZeviceButton, [none] pals_ui.ActionPals);
    zox_on_add(pal_command_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(pal_command_event, [none] args.ArgInvoke);
    spawn_actions_pals(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 9,
        .spawn = &spawn_player_menu_pals,
        .component_id = zox_id(MenuPals),
        .texture_name = "taskbar_pals",
        .tooltip_text = "Pals"
    });
}
