#include "mesh_clone_sync.c"
#include "settings.c"

static void app_initialize_rendering3_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_rendering3(world, it->entities[i]);
    }
}

void zox_events_rendering3(ecs* world) {
    zox_on_add(app_initialize_rendering3_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        rendering3_settings_observer_callback,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
    // when a cloned mesh is rebuilt, copy its data into its clones
    zox_on_add(
        mesh_clone_sync_event,
        [in] rendering.MeshIndicies,
        [in] rendering.MeshVertices,
        [in] rendering.MeshColors,
        [none] rendering.MeshDirty,
        [none] rendering3.MeshCloned,
    );
}
