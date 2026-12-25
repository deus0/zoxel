#include "settings.c"

static void process_launch_portals(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "portals"), argv)) {
            process_arguments_portals(world, argv, 3);
        }
    }
}

static void material_portal_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialPortal data = create_MaterialPortal(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialPortal, data);
    }
}

static void gpu_restore_portals_event(iter* it) {
    zox_sys_world();
    zox_gpu_relocate(MaterialPortal);
}

void zox_events_portals(ecs* world) {
    zox_on_add(app_initialize_portals_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(portals_settings_on_dirty, [none] settings.Setting, [none] core.Dirty);
    zox_on_add(process_launch_portals, [none] args.ArgInvoke);
    zox_on_add(portal_traversed_event, [none] portals.PortalTraversed);
    zox_on_add(material_portal_ready_event, [none] rendering.MaterialReady, [none] portals.MaterialPortal);
    zox_on_add(gpu_restore_portals_event, [none] rendering.RenderingRestored);
}
