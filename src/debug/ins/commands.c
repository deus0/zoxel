zox_tag(DebugCommand);

static void debug_commands_app_event(iter* it) {
    zox_sys_world();
    static const char* names[] = { "gizmos", "overlays", "cheats", "manual-tests" };
    for (int i = 0; i < it->count; i++) {
        for (byte j = 0; j < sizeof(names) / sizeof(*names); j++) {
            const entity arg = spawn_arg(world, it->entities[i], names[j]);
            zox_add(arg, DebugCommand);
            char usage[64];
            snprintf(usage, sizeof(usage), "/%s", names[j]);
            set_ArgUsage(world, arg, usage);
#ifndef zox_debug
            zox_add(arg, ArgHidden);
#endif
        }
    }
}

static void debug_commands_arg_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity request = it->entities[i];
        const entity arg = zox_get_link(world, request, ArgLink);
        if (!zox_valid(arg) || !zox_has(arg, DebugCommand)) {
            continue;
        }
        const entity panel = zox_get_link(world, request, ArgReplyLink);
        const entity player = panel ? zox_get_link(world, panel, PlayerLink) : 0;
        if (!zox_valid(player)) {
            finish_arg(world, request, "Player canvas unavailable");
            continue;
        }
        const char* name = zox_get(arg, ZoxName)->value;
        if (!strcmp(name, "gizmos")) {
            toggle_gizmos(world, player);
        } else if (!strcmp(name, "overlays")) {
            toggle_debug_overlays(world, player);
        } else if (!strcmp(name, "cheats")) {
            toggle_debug_cheats(world, player);
        } else if (!strcmp(name, "manual-tests")) {
            toggle_debug_manual_tests(world, player);
        }
        finish_arg(world, request, "Toggled developer panel");
    }
}

static void register_debug_commands(ecs* world) {
    zoxd_nf_tag(DebugCommand);
    zox_on_add(debug_commands_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(debug_commands_arg_event, [none] args.ArgInvoke);
}
