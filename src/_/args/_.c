// Named args belong to a manager. Invokers can link to any manager.
zox_tag(Arg);
zox_tag(ArgManagerLink);
zox_tag(ArgLink);
zox_tag(ArgReplyLink);
zox_tag(ArgInvoke);
zox_tag(ArgResultReady);
zox_tag(ArgHelp);
zox_tag(ArgHidden);
zox_tag(LaunchArg);
zoxc_fixed_string(ArgUsage, 96);
zoxc_fixed_string(ArgText, 128);
zoxc_fixed_string(ArgResult, 4096);

byte prepare_launch_arguments(int argc, char* argv[]) {
    byte launch_help = 0;
    for (int i = 1; i < argc; i++) {
        launch_help |= !strcmp(argv[i], "--help") || !strcmp(argv[i], "-h");
        if (!strcmp(argv[i], "--verbose")) {
            is_verbose = 1;
        }
        if (!strcmp(argv[i], "--tst")) {
#ifdef zox_windows
            setvbuf(stdout, NULL, _IONBF, 0);
#else
            setvbuf(stdout, NULL, _IOLBF, 0);
#endif
            setvbuf(stderr, NULL, _IONBF, 0);
        }
    }
    return launch_help;
}

entity spawn_arg(ecs* world, entity manager, const char* name) {
    const entity arg = zox_new();
    zox_add(arg, Arg);
    zox_set_parent(world, arg, manager);
    set_ZoxName(world, arg, name);
    return arg;
}

entity spawn_launch_arg(ecs* world, entity owner, const char* name) {
    const entity arg = spawn_arg(world, owner, name);
    zox_add(arg, LaunchArg);
    return arg;
}

void spawn_launch_args(ecs* world, entity owner, const char** names, byte count) {
    for (byte i = 0; i < count; i++) {
        spawn_launch_arg(world, owner, names[i]);
    }
}

entity find_arg(ecs* world, entity manager, const char* name) {
    if (!zox_valid(manager)) {
        return 0;
    }
    iter children = zox_children(world, manager);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            if (!zox_has(child, Arg)) {
                continue;
            }
            const ZoxName* child_name = zox_get(child, ZoxName);
            if (child_name && !strcmp(child_name->value, name)) {
                zox_children_end(children);
                return child;
            }
        }
    }
    return 0;
}

entity invoke_arg(ecs* world, entity arg, entity reply, const char* text) {
    const entity request = zox_new();
    zox_link(world, request, ArgLink, arg);
    if (reply) {
        zox_link(world, request, ArgReplyLink, reply);
    }
    set_ArgText(world, request, text);
    zox_add(request, ArgInvoke);
    return request;
}

void finish_arg(ecs* world, entity request, const char* message) {
    set_ArgResult(world, request, message);
    zox_add(request, ArgResultReady);
}

byte parse_arg_number(const char* text, double* value) {
    char* end;
    const double parsed = strtod(text, &end);
    if (end == text || *end || !isfinite(parsed)) {
        return 0;
    }
    *value = parsed;
    return 1;
}

byte launch_argument(ecs* world, entity request, entity owner, char** argv) {
    const entity arg = zox_get_link(world, request, ArgLink);
    if (!zox_valid(arg) || !zox_has(arg, LaunchArg) || zox_get_parent(world, arg) != owner) {
        return 0;
    }
    argv[0] = "zoxel";
    argv[1] = (char*) zox_get(arg, ZoxName)->value;
    argv[2] = (char*) zox_get(request, ArgText)->value;
    return 1;
}

void process_launch_arguments(ecs* world, char** argv, int count) {
    for (int i = 1; i < count; i++) {
        zox_each_begin(Arg);
            if (zox_has(e, LaunchArg)) {
                const ZoxName* arg_name = zox_get(e, ZoxName);
                if (arg_name && !strcmp(arg_name->value, argv[i])) {
                    const entity request = invoke_arg(world, e, 0, i + 1 < count ? argv[i + 1] : "");
                    zox_delete(request);
                }
            }
        zox_each_end();
    }
}

static void process_launch_flecs(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "core"), argv)) {
            process_arguments_flecs(world, argv, 3);
        }
    }
}

#include "help.c"

void import_args(ecs* world) {
    zox_module(args);
    zoxd_nf_tag(Arg);
    zoxd_nf_link(ArgManagerLink);
    zoxd_tag(ArgLink);
    zoxd_tag(ArgReplyLink);
    zoxd_tag_event(ArgInvoke);
    zoxd_tag_event(ArgResultReady);
    zoxd_nf_tag(ArgHelp);
    zoxd_nf_tag(ArgHidden);
    zoxd_nf_tag(LaunchArg);
    zoxd_fixed_string(ArgUsage);
    zoxd_fixed_string(ArgText);
    zoxd_fixed_string(ArgResult);
    zox_on_add(arg_help_event, [none] args.ArgInvoke);
    zox_on_add(process_launch_flecs, [none] args.ArgInvoke);
    static const char* launch_args[] = { "--fps", "--singlethread", "-p", "--profiler" };
    spawn_launch_args(world, zox_lookup(world, "core"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
}
