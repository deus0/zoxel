#include "device_mode_ui.c"
#include "terminal.c"
#include "menu_game.c"
#include "crosshair.c"
#include "load3.c"
#include "load_chunks.c"
#include "navigator.c"
#include "player_join.c"
#include "data_mouse.c"
#include "hold.c"

void zox_systems_game_ui(ecs *world) {
    zox_system_1(
        raycast_crosshair_system,
        zoxp_spawn,
        [in] vrays.RaycastVoxelData,
        [none] players.PlayerCharacter,
        [none] !raycasts.RaycastHanded
    );
    zox_system(
        taskbar_begin_system,
        zoxp_initialize,
        [none] windows.Window,
        [none] core.Initialize,
    );
     // NOTE: must update before ??
    zox_system_1(
        device_mode_ui_system,
        zoxp_spawn,
        [in] inputs.DeviceModeDirty,
        [in] inputs.LastDeviceMode,
        [in] inputs.DeviceMode,
        [none] players.Player,
    );
    // main thread: players join and leave, its ui spawns
    zox_system_1(
        player_join_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
    // The in-game terminal (`): opens a panel and its text input.
    zox_system_1(
        player_terminal_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
    // main thread ones go in zoxp_spawn, with the rest: one in pre_physics split its workers (2 merges, tst pipeline_syncs)
    // main thread: it writes every player's camera
    zox_system_1(load_lids_system, zoxp_spawn, 0);
    // main thread: it opens and closes uis
    zox_system_1(
        navigator_shift_system,
        zoxp_spawn,
        [in] players.PlayerState,
        [none] players.Player
    );
    // main thread: it sets links (the held item's icon off the mouse, top right for a navigator)
    zox_system_1(
        data_mouse_corner_system,
        zoxp_spawn,
        [in] layouts.Anchor,
        [in] layouts.LayoutSize,
        [out] layouts.LayoutPosition,
        [none] ui_containers.DataMouse
    );
    zox_system(
        hold_particles_system,
        zoxp_update,
        [in] interactions.HoldTime,
        [in] interactions.HoldEffectLink,
        [none] interactions.Holding
    );
    // main thread: it sets texts
    zox_system_1(
        load_ui_chunks_system,
        zoxp_spawn,
        [none] huds.LoadUIChunks
    );
    zox_system_1(
        load_ui_bar_system,
        zoxp_spawn,
        [out] ui.BarLevel,
        [none] huds.LoadUIBar
    );
}
